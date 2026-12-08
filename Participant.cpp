#include "header/Participant.h"
#include "header/Tournament.h"
#include "header/FileManager.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cstdio>
#include <cctype>
#include <fstream>
#include <limits>

static std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> cols;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, ',')) {
        cols.push_back(token);
    }
    if (!line.empty() && line.back() == ',') cols.push_back("");
    return cols;
}

static std::string joinCsv(const std::vector<std::string>& cols) {
    std::string line;
    for (size_t i = 0; i < cols.size(); ++i) {
        if (i != 0) line += ",";
        line += cols[i];
    }
    return line;
}

static std::string fitTableCell(const std::string& value, size_t width) {
    if (value.size() <= width) return value;
    if (width <= 3) return value.substr(0, width);
    return value.substr(0, width - 3) + "...";
}

static void printTableBorder(const std::vector<size_t>& widths) {
    std::cout << "+";
    for (size_t width : widths) std::cout << std::string(width + 2, '-') << "+";
    std::cout << "\n";
}

static void printTableRow(const std::vector<std::string>& cells,
                          const std::vector<size_t>& widths) {
    std::cout << "|";
    for (size_t i = 0; i < widths.size(); ++i) {
        const std::string value = i < cells.size() ? fitTableCell(cells[i], widths[i]) : "";
        std::cout << " " << std::left << std::setw(static_cast<int>(widths[i]))
                  << value << " |";
    }
    std::cout << "\n";
}

static void printTableHeader(const std::vector<std::string>& headers,
                             const std::vector<size_t>& widths) {
    printTableBorder(widths);
    printTableRow(headers, widths);
    printTableBorder(widths);
}

static bool parseRupiah(const std::string& value, long long& amount, bool allowDash) {
    if (allowDash && (value.empty() || value == "-")) {
        amount = 0;
        return true;
    }

    amount = 0;
    bool hasDigit = false;
    for (char ch : value) {
        if (ch == '.') continue;
        if (ch < '0' || ch > '9') return false;
        hasDigit = true;
        int digit = ch - '0';
        if (amount > (std::numeric_limits<long long>::max() - digit) / 10) return false;
        amount = amount * 10 + digit;
    }
    return hasDigit;
}

static std::string formatRupiah(long long amount) {
    std::string digits = std::to_string(amount);
    for (int position = static_cast<int>(digits.size()) - 3; position > 0; position -= 3) {
        digits.insert(static_cast<size_t>(position), ".");
    }
    return digits;
}

static int readChoice(const std::string& prompt) {
    int val;
    while (true) {
        std::cout << prompt;
        std::cin >> val;
        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "[ERROR] Masukkan angka!\n";
        } else {
            std::cin.ignore(10000, '\n');
            return val;
        }
    }
}

// Menjumlahkan kolom Prize pada riwayat akun peserta.
// totalPrize = total hadiah, wins = jumlah turnamen yang masuk juara 1-3,
// joined = jumlah turnamen yang pernah diikuti. Return false kalau ada nilai prize yang rusak.
static bool calculatePlayerRevenue(const std::string& username, long long& totalPrize,
                                   int& wins, int& joined) {
    totalPrize = 0;
    wins = 0;
    joined = 0;
    std::vector<std::string> lines = FileManager::readFile("data/accounts/" + username + ".csv");
    for (size_t i = 1; i < lines.size(); ++i) {
        std::vector<std::string> c = splitCsv(lines[i]);
        if (c.size() < 8 || c[1].empty() || c[1] == "-") continue;
        ++joined;

        long long prize = 0;
        if (!parseRupiah(c[6], prize, true)) return false;
        if (prize > std::numeric_limits<long long>::max() - totalPrize) return false;
        totalPrize += prize;
        if (c[5] != "-" && !c[5].empty()) ++wins;
    }
    return true;
}

static void printPlayerRevenue(const std::string& username) {
    long long totalPrize = 0;
    int wins = 0;
    int joined = 0;
    if (!calculatePlayerRevenue(username, totalPrize, wins, joined)) {
        std::cout << "[ERROR] Revenue tidak dapat dihitung karena data prize tidak valid.\n";
        return;
    }
    std::cout << "Total turnamen diikuti     : " << joined << "\n";
    std::cout << "Total juara (#1-#3)        : " << wins << "\n";
    std::cout << "Total revenue hadiah       : Rp" << formatRupiah(totalPrize) << "\n";
}

void Participant::showMenu() {
    int choice = 0;
    while (choice != 3) {
        std::cout << "\n=== MENU PARTICIPANT ===\n";
        std::cout << "1. Open Tournament\n";
        std::cout << "2. Profile\n";
        std::cout << "3. Log Out\n";
        choice = readChoice("Pilih (1-3): ");

        if (choice == 1) menuOpenTournament();
        else if (choice == 2) {
            menuProfile();
            if (username.empty()) break;
        }
        else if (choice != 3) std::cout << "[ERROR] Pilihan salah!\n";
    }
}
void Participant::menuOpenTournament() {
    int choice = 0;
    while (choice != 3) {
        std::cout << "\n--- OPEN TOURNAMENT ---\n";
        std::cout << "1. List Turnamen Terbuka\n";
        std::cout << "2. List Turnamen Diikuti\n";
        std::cout << "3. Kembali\n";
        choice = readChoice("Pilih (1-3): ");

        if (choice == 1) {
            viewOpenTournaments();
            int subChoice = 0;
            while (subChoice != 2) {
                std::cout << "\n1. Daftar Turnamen\n2. Kembali\n";
                subChoice = readChoice("Pilih (1-2): ");
                if (subChoice == 1) {
                    registerTournament();
                } else if (subChoice != 2) {
                    std::cout << "[ERROR] Pilihan salah!\n";
                }
            }
        } else if (choice == 2) {
            viewJoinedTournaments();
            int subChoice = 0;
            while (subChoice != 2) {
                std::cout << "\n1. Cek Detail Turnamen\n2. Kembali\n";
                subChoice = readChoice("Pilih (1-2): ");
                if (subChoice == 1) {
                    viewJoinedTournamentDetail();
                } else if (subChoice != 2) {
                    std::cout << "[ERROR] Pilihan salah!\n";
                }
            }
        } else if (choice != 3) {
            std::cout << "[ERROR] Pilihan salah!\n";
        }
    }
}

void Participant::viewOpenTournaments() {
    Tournament::refreshStatuses();
    std::vector<std::string> lines = FileManager::readFile("data/tournament.csv");
    std::vector<std::string> pLines = FileManager::readFile("data/participants.csv");

    const std::vector<size_t> widths = {6, 12, 8, 6, 12, 11, 10, 13, 13};
    printTableHeader({"ID", "Turnamen", "Game", "Slot", "Jadwal Main", "Venue", "Fee", "Rules", "Status"},
                     widths);

    bool ada = false;
    for (const std::string& line : lines) {
        std::vector<std::string> c = splitCsv(line);
        if (c.size() < 5 || c[0] == "ID_Turnamen" || c[0] == "ID") continue;
        bool baru = (c.size() >= 15);
        std::string status = baru ? c[14] : c[4];
        if (status != "Open" && status != "OPEN" && status != "Segera Dibuka") continue;
        ada = true;

        int jml = 0;
        for (const std::string& pl : pLines) {
            std::vector<std::string> pc = splitCsv(pl);
            if (!pc.empty() && pc[0] == c[0]) jml++;
        }

        std::string tgl = "-";
        if (baru && !c[7].empty()) {
            tgl = c[7];
            if (c.size() >= 9 && !c[8].empty() && c[8] != "-" && c[8] != c[7]) {
                tgl += " s/d " + c[8];
            }
        }
        std::string venue = (baru && !c[4].empty()) ? c[4] : "-";
        long long feeAmount = 0;
        if (baru && c.size() > 12 && !parseRupiah(c[12], feeAmount, true)) {
            std::cout << "[ERROR] Fee turnamen " << c[0] << " tidak valid; turnamen dilewati.\n";
            continue;
        }
        std::string fee = feeAmount == 0 ? "-" : "Rp" + formatRupiah(feeAmount);

        std::string rules = "-";
        if (baru && c.size() >= 19 && !c[18].empty()) rules = c[18];
        else if (!baru && c.size() >= 6 && !c[5].empty()) rules = c[5];

        printTableRow({c[0], c[1], c[2], std::to_string(jml) + "/" + c[3],
                       tgl, venue, fee, rules, status}, widths);
    }
    if (!ada) {
        std::cout << "Belum ada turnamen Open atau Segera Dibuka.\n";
        printTableRow({"-", "Belum ada turnamen", "-", "-", "-", "-", "-", "-", "-"}, widths);
    }
    printTableBorder(widths);
}
void Participant::registerTournament() {
    Tournament::refreshStatuses();
    std::string targetId;
    std::cout << "\nMasukkan ID Turnamen: ";
    std::cin >> targetId;
    std::cin.ignore(10000, '\n');

    std::vector<std::string> lines = FileManager::readFile("data/tournament.csv");
    std::vector<std::string> sel;
    for (const std::string& line : lines) {
        std::vector<std::string> c = splitCsv(line);
        if (c.size() >= 5 && c[0] == targetId) { sel = c; break; }
    }

    if (sel.empty()) { std::cout << "[GAGAL] ID Turnamen tidak ditemukan!\n"; return; }

    bool baru = (sel.size() >= 15);
    std::string status = baru ? sel[14] : sel[4];
    if (status == "Segera Dibuka") {
        std::cout << "[GAGAL] Pendaftaran turnamen belum dibuka (Status: Segera Dibuka, buka tgl "
                  << sel[5] << ").\n";
        return;
    }
    if (status != "Open" && status != "OPEN") {
        std::cout << "[GAGAL] Turnamen sudah ditutup (" << status << ").\n";
        return;
    }

    int maxSlots = 0;
    try { maxSlots = std::stoi(sel[3]); } catch (...) { maxSlots = 0; }

    std::vector<std::string> pLines = FileManager::readFile("data/participants.csv");
    int count = 0;
    for (const std::string& pl : pLines) {
        std::vector<std::string> pc = splitCsv(pl);
        if (pc.size() >= 4 && pc[0] == targetId) {
            count++;
            if (pc[3] == username) {
                std::cout << "[INFO] Kamu sudah terdaftar dengan tim: " << pc[2] << "\n";
                return;
            }
        }
    }

    if (maxSlots > 0 && count >= maxSlots) {
        std::cout << "[GAGAL] Slot turnamen sudah penuh!\n";
        return;
    }

    long long feeAmount = 0;
    if (baru && sel.size() > 12 && !parseRupiah(sel[12], feeAmount, true)) {
        std::cout << "[GAGAL] Fee turnamen tidak valid; pendaftaran dibatalkan.\n";
        return;
    }

    std::string rules = "-";
    if (baru && sel.size() >= 19 && !sel[18].empty()) rules = sel[18];
    else if (!baru && sel.size() >= 6 && !sel[5].empty()) rules = sel[5];

    std::string jadwal = baru ? sel[7] : "-";
    if (baru && sel.size() >= 9 && !sel[8].empty() && sel[8] != "-" && sel[8] != sel[7]) {
        jadwal += " s/d " + sel[8];
    }

    std::cout << "\n--- DETAIL TURNAMEN ---\n";
    std::cout << "Turnamen        : " << sel[1] << " (" << sel[2] << ")\n";
    std::cout << "Jadwal Main     : " << jadwal << "\n";
    std::cout << "Venue           : " << (baru ? sel[4] : "-") << "\n";
    std::cout << "Rules           : " << rules << "\n";
    if (feeAmount == 0) {
        std::cout << "Fee Registrasi  : - (Gratis)\n";
    } else {
        std::cout << "Fee Registrasi  : Rp" << formatRupiah(feeAmount) << " per tim\n";
    }

    std::string teamName;
    std::cout << "Masukkan Nama Tim (0 untuk batal): ";
    std::getline(std::cin, teamName);
    if (teamName == "0" || teamName.empty()) return;

    if (feeAmount > 0) {
        while (true) {
            std::string feeInput;
            std::cout << "Masukkan nominal fee (Rp" << formatRupiah(feeAmount)
                      << ", 0 untuk batal): ";
            std::getline(std::cin, feeInput);
            if (feeInput == "0") return;

            long long enteredAmount = 0;
            if (parseRupiah(feeInput, enteredAmount, false) && enteredAmount == feeAmount) {
                break;
            }
            std::cout << "[GAGAL] Nominal tidak sesuai! Silakan masukkan nominal yang benar "
                         "(ketik 0 untuk batal).\n";
        }
    }

    if (!FileManager::appendToFile("data/participants.csv", sel[0] + "," + sel[1] + "," + teamName + "," + username)) {
        std::cout << "[ERROR] Gagal menyimpan pendaftaran tim.\n";
        return;
    }

    std::string accPath = "data/accounts/" + username + ".csv";
    if (!FileManager::readFile(accPath).empty()) {
        if (!FileManager::appendToFile(accPath, "," + sel[1] + "," + sel[2] + "," + jadwal + "," + teamName + ",-,0," + (baru ? sel[4] : "-"))) {
            std::cout << "[ERROR] Pendaftaran tersimpan, tetapi riwayat akun gagal diperbarui.\n";
        }
    }

    if (!baru && maxSlots > 0 && (count + 1) >= maxSlots) {
        std::vector<Tournament> legacy = Tournament::loadTournaments();
        for (Tournament& t : legacy) {
            if (t.getId() == sel[0]) { t.setStatus("Full"); break; }
        }
        if (!legacy.empty() && !Tournament::updateAllTournaments(legacy)) {
            std::cout << "[ERROR] Pendaftaran tersimpan, tetapi status slot turnamen gagal diperbarui.\n";
        }
    }
    Tournament::refreshStatuses();
    std::cout << "[SUKSES] Tim \"" << teamName << "\" berhasil didaftarkan!\n";
}
void Participant::viewJoinedTournaments() {
    std::vector<std::string> pLines = FileManager::readFile("data/participants.csv");
    std::vector<std::string> tLines = FileManager::readFile("data/tournament.csv");

    const std::vector<size_t> widths = {7, 15, 14, 15, 11, 16};
    printTableHeader({"ID", "Turnamen", "Tim", "Tgl Main", "Game", "Venue"}, widths);

    bool ada = false;
    for (const std::string& pl : pLines) {
        std::vector<std::string> pc = splitCsv(pl);
        if (pc.size() >= 4 && pc[3] == username) {
            ada = true;
            std::string tgl = "-", game = "-", venue = "-";
            for (const std::string& tl : tLines) {
                std::vector<std::string> tc = splitCsv(tl);
                if (tc.size() >= 5 && tc[0] == pc[0]) {
                    bool baru = (tc.size() >= 15);
                    game = tc[2];
                    if (baru && !tc[7].empty()) {
                        tgl = tc[7];
                        if (tc.size() >= 9 && !tc[8].empty() && tc[8] != "-" && tc[8] != tc[7]) {
                            tgl += " s/d " + tc[8];
                        }
                    }
                    venue = (baru && !tc[4].empty()) ? tc[4] : "-";
                    break;
                }
            }
            printTableRow({pc[0], pc[1], pc[2], tgl, game, venue}, widths);
        }
    }
    if (!ada) {
        std::cout << "Kamu belum mendaftarkan tim ke turnamen mana pun.\n";
        printTableRow({"-", "-", "-", "-", "-", "-"}, widths);
    }
    printTableBorder(widths);
}

void Participant::viewJoinedTournamentDetail() {
    Tournament::refreshStatuses();
    std::string targetId;
    std::cout << "\nMasukkan ID Turnamen yang diikuti (kosongkan untuk batal): ";
    std::getline(std::cin, targetId);
    if (targetId.empty()) return;

    // Cek dulu apakah user ini benar-benar terdaftar di turnamen tersebut
    std::vector<std::string> pLines = FileManager::readFile("data/participants.csv");
    std::vector<std::vector<std::string> > teams;
    std::string myTeam = "";
    for (const std::string& pl : pLines) {
        std::vector<std::string> pc = splitCsv(pl);
        if (pc.size() >= 4 && pc[0] == targetId) {
            teams.push_back(pc);
            if (pc[3] == username) myTeam = pc[2];
        }
    }
    if (myTeam.empty()) {
        std::cout << "[GAGAL] Kamu tidak terdaftar pada turnamen dengan ID \"" << targetId << "\".\n";
        return;
    }

    std::vector<Tournament> all = Tournament::loadTournaments();
    const Tournament* t = nullptr;
    for (const Tournament& item : all) {
        if (item.getId() == targetId) { t = &item; break; }
    }
    if (t == nullptr) {
        std::cout << "[INFO] Data turnamen sudah tidak tersedia (kemungkinan dihapus penyelenggara).\n";
        std::cout << "Tim kamu sebelumnya: " << myTeam << "\n";
        return;
    }

    std::string jadwal = t->getMainDate();
    if (!t->getFinishDate().empty() && t->getFinishDate() != "-" &&
        t->getFinishDate() != t->getMainDate()) {
        jadwal += " s/d " + t->getFinishDate();
    }

    std::cout << "\n--- DETAIL TURNAMEN YANG DIIKUTI ---\n";
    std::cout << "ID Turnamen       : " << t->getId() << "\n";
    std::cout << "Nama Turnamen     : " << t->getName() << "\n";
    std::cout << "Game              : " << t->getGame() << "\n";
    std::cout << "Venue             : " << t->getVenue() << "\n";
    std::cout << "Rules             : " << t->getRules() << "\n";
    std::cout << "Registrasi        : " << t->getRegistrationOpen() << " s/d "
              << t->getRegistrationClose() << "\n";
    std::cout << "Jadwal Main       : " << jadwal << "\n";
    std::cout << "Penyelenggara     : " << t->getOrganizer() << "\n";
    std::cout << "Slot Tim          : " << teams.size() << "/" << t->getMaxSlots() << "\n";
    std::cout << "Fee Registrasi    : "
              << (t->getRegistrationFee() == 0 ? "-" : "Rp" + formatRupiah(t->getRegistrationFee()))
              << "\n";
    std::cout << "Prizepool         : Rp" << formatRupiah(t->getPrizePool()) << "\n";
    std::cout << "Status            : " << t->getStatus() << "\n";
    std::cout << "Tim Kamu          : " << myTeam << "\n";

    if (t->getStatus() == "Selesai") {
        long long pool = t->getPrizePool();
        long long first = (pool / 100) * 50 + ((pool % 100) * 50) / 100;
        long long second = (pool / 100) * 30 + ((pool % 100) * 30) / 100;
        long long third = pool - first - second;
        std::cout << "\nHasil Turnamen:\n";
        const std::vector<size_t> rw = {6, 24, 18};
        printTableHeader({"Posisi", "Nama Tim", "Prize"}, rw);
        printTableRow({"1", t->getFirstPlace(), "Rp" + formatRupiah(first)}, rw);
        printTableRow({"2", t->getSecondPlace(), "Rp" + formatRupiah(second)}, rw);
        printTableRow({"3", t->getThirdPlace(), "Rp" + formatRupiah(third)}, rw);
        printTableBorder(rw);
    }

    std::cout << "\nDaftar Partisipan:\n";
    const std::vector<size_t> widths = {5, 24, 20, 10};
    printTableHeader({"No.", "Nama Tim", "Leader", "Ket."}, widths);
    for (size_t i = 0; i < teams.size(); ++i) {
        printTableRow({std::to_string(i + 1), teams[i][2], teams[i][3],
                       teams[i][3] == username ? "Kamu" : ""}, widths);
    }
    printTableBorder(widths);
}

void Participant::menuProfile() {
    int choice = 0;
    while (choice != 5) {
        std::cout << "\n--- PROFILE (" << username << ") ---\n";
        printPlayerRevenue(username);
        std::cout << "------------------------------------\n";
        std::cout << "1. Lihat Riwayat Turnamen\n";
        std::cout << "2. Ubah Nama\n";
        std::cout << "3. Ubah Password\n";
        std::cout << "4. Hapus Akun\n";
        std::cout << "5. Kembali\n";
        choice = readChoice("Pilih (1-5): ");

        if (choice == 1) viewTournamentHistory();
        else if (choice == 2) changeUsername();
        else if (choice == 3) changePassword();
        else if (choice == 4) {
            deleteAccount();
            if (username.empty()) return;
        }
        else if (choice != 5) std::cout << "[ERROR] Pilihan salah!\n";
    }
}

void Participant::viewTournamentHistory() {
    std::vector<std::string> lines = FileManager::readFile("data/accounts/" + username + ".csv");

    const std::vector<size_t> widths = {15, 10, 14, 12, 4, 11, 16};
    printTableHeader({"Turnamen", "Game", "Tgl Main", "Tim", "#", "Prize", "Venue"},
                     widths);

    bool ada = false;
    for (size_t i = 1; i < lines.size(); ++i) {
        std::vector<std::string> c = splitCsv(lines[i]);
        if (c.size() >= 8 && !c[1].empty() && c[1] != "-") {
            ada = true;
            printTableRow({c[1], c[2], c[3], c[4], c[5], c[6], c[7]}, widths);
        }
    }
    if (!ada) {
        std::cout << "Belum ada riwayat turnamen.\n";
        printTableRow({"-", "-", "-", "-", "-", "-", "-"}, widths);
    }
    printTableBorder(widths);
    printPlayerRevenue(username);
}

void Participant::changeUsername() {
    std::cout << "\n--- UBAH NAMA ---\n";
    std::cout << "1. Lanjutkan Ubah Nama\n";
    std::cout << "2. Kembali\n";
    if (readChoice("Pilih (1-2): ") != 1) {
        std::cout << "Perubahan nama dibatalkan.\n";
        return;
    }

    std::string oldUsername = username;
    std::string newUsername;
    std::cout << "Masukkan Username Baru : ";
    std::getline(std::cin, newUsername);

    if (newUsername.empty() || newUsername.find(',') != std::string::npos) {
        std::cout << "[GAGAL] Username tidak boleh kosong atau mengandung koma!\n";
        return;
    }

    for (char ch : newUsername) {
        unsigned char val = static_cast<unsigned char>(ch);
        if (!std::isalnum(val) && ch != '_' && ch != '-' && ch != '.') {
            std::cout << "[GAGAL] Username hanya boleh berisi huruf, angka, titik, garis bawah, atau tanda hubung!\n";
            return;
        }
    }

    for (char& ch : newUsername) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }

    if (newUsername == oldUsername) {
        std::cout << "[GAGAL] Username baru sama dengan username saat ini!\n";
        return;
    }

    std::string oldPath = "data/accounts/" + oldUsername + ".csv";
    std::string newPath = "data/accounts/" + newUsername + ".csv";

    std::ifstream checkOld(oldPath.c_str());
    if (!checkOld.good()) {
        std::cout << "[ERROR] File akun saat ini tidak ditemukan!\n";
        return;
    }
    checkOld.close();

    std::ifstream checkNew(newPath.c_str());
    if (checkNew.good()) {
        std::cout << "[GAGAL] Username \"" << newUsername << "\" sudah digunakan!\n";
        return;
    }
    checkNew.close();

    std::string confirmChoice;
    std::cout << "Ubah username dari \"" << oldUsername << "\" menjadi \"" << newUsername << "\"? (y/n): ";
    std::getline(std::cin, confirmChoice);
    if (confirmChoice != "y" && confirmChoice != "Y") {
        std::cout << "Perubahan nama dibatalkan.\n";
        return;
    }

    if (std::rename(oldPath.c_str(), newPath.c_str()) != 0) {
        std::cout << "[ERROR] Gagal mengganti nama file akun!\n";
        return;
    }

    std::vector<std::string> pLines = FileManager::readFile("data/participants.csv");
    std::vector<std::string> updatedParticipants;
    for (const std::string& line : pLines) {
        std::vector<std::string> cols = splitCsv(line);
        if (cols.size() >= 4 && cols[3] == oldUsername) {
            cols[3] = newUsername;
            updatedParticipants.push_back(joinCsv(cols));
        } else {
            updatedParticipants.push_back(line);
        }
    }
    FileManager::writeAll("data/participants.csv", updatedParticipants);

    username = newUsername;
    std::cout << "[SUKSES] Username berhasil diubah menjadi \"" << username << "\"!\n";
}

void Participant::changePassword() {
    std::string accPath = "data/accounts/" + username + ".csv";
    std::vector<std::string> lines = FileManager::readFile(accPath);
    if (lines.size() < 2) { std::cout << "[ERROR] File akun tidak ditemukan!\n"; return; }

    std::cout << "\n--- UBAH PASSWORD ---\n";
    std::cout << "1. Lanjutkan Ubah Password\n";
    std::cout << "2. Kembali\n";
    if (readChoice("Pilih (1-2): ") != 1) {
        std::cout << "Perubahan password dibatalkan.\n";
        return;
    }

    std::string oldPass, newPass, confirmPass;
    std::cout << "Masukkan Password Lama : ";
    std::getline(std::cin, oldPass);
    std::vector<std::string> row2 = splitCsv(lines[1]);
    if (row2.empty() || row2[0] != oldPass) {
        std::cout << "[GAGAL] Password lama salah!\n";
        return;
    }

    std::cout << "Masukkan Password Baru : ";
    std::getline(std::cin, newPass);
    if (newPass.empty() || newPass.find(',') != std::string::npos) {
        std::cout << "[GAGAL] Password baru tidak boleh kosong atau mengandung koma!\n";
        return;
    }
    if (newPass == oldPass) {
        std::cout << "[GAGAL] Password baru tidak boleh sama dengan password lama!\n";
        return;
    }

    std::cout << "Konfirmasi Password    : ";
    std::getline(std::cin, confirmPass);
    if (newPass != confirmPass) {
        std::cout << "[GAGAL] Konfirmasi password tidak cocok!\n";
        return;
    }

    row2[0] = newPass;
    lines[1] = joinCsv(row2);
    if (!FileManager::writeAll(accPath, lines)) {
        std::cout << "[ERROR] Password tidak berhasil disimpan.\n";
        return;
    }
    password = newPass;
    std::cout << "[SUKSES] Password berhasil diubah!\n";
}

void Participant::deleteAccount() {
    std::string accPath = "data/accounts/" + username + ".csv";
    std::vector<std::string> lines = FileManager::readFile(accPath);
    if (lines.size() < 2) {
        std::cout << "[ERROR] File akun tidak ditemukan!\n";
        return;
    }

    std::string confirmPass, confirmChoice;
    std::cout << "\n--- HAPUS AKUN PERMANEN ---\n";
    std::cout << "1. Lanjutkan Hapus Akun\n";
    std::cout << "2. Kembali\n";
    int subChoice = readChoice("Pilih (1-2): ");
    if (subChoice != 1) {
        std::cout << "Penghapusan akun dibatalkan.\n";
        return;
    }

    std::cout << "Masukkan Password untuk konfirmasi : ";
    std::getline(std::cin, confirmPass);

    std::vector<std::string> row2 = splitCsv(lines[1]);
    if (row2.empty() || row2[0] != confirmPass) {
        std::cout << "[GAGAL] Password salah! Penghapusan akun dibatalkan.\n";
        return;
    }

    std::cout << "Yakin ingin menghapus akun \"" << username << "\" secara permanen? (y/n): ";
    std::getline(std::cin, confirmChoice);

    if (confirmChoice == "y" || confirmChoice == "Y") {
        if (std::remove(accPath.c_str()) == 0) {
            std::cout << "[SUKSES] Akun \"" << username << "\" berhasil dihapus. Mengeluarkan sesi...\n";
            username = "";
        } else {
            std::cout << "[ERROR] Gagal menghapus file akun!\n";
        }
    } else {
        std::cout << "Penghapusan akun dibatalkan.\n";
    }
}
