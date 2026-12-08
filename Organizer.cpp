#include "header/Organizer.h"
#include "header/Tournament.h"
#include "header/FileManager.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <sstream>
#include <vector>

namespace {
struct RegisteredTeam {
    std::string tournamentId;
    std::string tournamentName;
    std::string teamName;
    std::string username;
};

std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> columns;
    std::stringstream stream(line);
    std::string value;
    while (std::getline(stream, value, ',')) columns.push_back(value);
    if (!line.empty() && line.back() == ',') columns.push_back("");
    return columns;
}

std::string joinCsv(const std::vector<std::string>& columns) {
    std::string line;
    for (size_t i = 0; i < columns.size(); ++i) {
        if (i != 0) line += ",";
        line += columns[i];
    }
    return line;
}

std::string fitTableCell(const std::string& value, size_t width) {
    if (value.size() <= width) return value;
    if (width <= 3) return value.substr(0, width);
    return value.substr(0, width - 3) + "...";
}

void printTableBorder(const std::vector<size_t>& widths) {
    std::cout << "+";
    for (size_t width : widths) std::cout << std::string(width + 2, '-') << "+";
    std::cout << "\n";
}

void printTableRow(const std::vector<std::string>& cells,
                   const std::vector<size_t>& widths) {
    std::cout << "|";
    for (size_t i = 0; i < widths.size(); ++i) {
        const std::string value = i < cells.size() ? fitTableCell(cells[i], widths[i]) : "";
        std::cout << " " << std::left << std::setw(static_cast<int>(widths[i]))
                  << value << " |";
    }
    std::cout << "\n";
}

void printTableHeader(const std::vector<std::string>& headers,
                      const std::vector<size_t>& widths) {
    printTableBorder(widths);
    printTableRow(headers, widths);
    printTableBorder(widths);
}

void printTableFooter(const std::vector<size_t>& widths) {
    printTableBorder(widths);
}

bool parseNumber(const std::string& value, long long& result, bool allowDots) {
    if (value.empty()) return false;
    result = 0;
    bool hasDigit = false;
    for (char ch : value) {
        if (allowDots && ch == '.') continue;
        if (ch < '0' || ch > '9') return false;
        hasDigit = true;
        const int digit = ch - '0';
        if (result > (std::numeric_limits<long long>::max() - digit) / 10) return false;
        result = result * 10 + digit;
    }
    return hasDigit;
}

std::string readCsvField(const std::string& prompt) {
    while (true) {
        std::string value;
        std::cout << prompt;
        std::getline(std::cin, value);
        if (value.empty()) {
            std::cout << "[ERROR] Nilai tidak boleh kosong.\n";
        } else if (value.find(',') != std::string::npos) {
            std::cout << "[ERROR] Koma tidak dapat digunakan karena data disimpan dalam CSV.\n";
        } else {
            return value;
        }
    }
}

std::string readOptionalCsvField(const std::string& prompt) {
    while (true) {
        std::string value;
        std::cout << prompt;
        std::getline(std::cin, value);
        if (value.find(',') == std::string::npos) return value;
        std::cout << "[ERROR] Koma tidak dapat digunakan karena data disimpan dalam CSV.\n";
    }
}

int readChoice(const std::string& prompt) {
    while (true) {
        std::string input;
        std::cout << prompt;
        std::getline(std::cin, input);
        long long value = 0;
        if (!parseNumber(input, value, false) ||
            value > std::numeric_limits<int>::max()) {
            std::cout << "[ERROR] Masukkan angka bulat yang valid.\n";
        } else {
            return static_cast<int>(value);
        }
    }
}

int readPositiveInteger(const std::string& prompt) {
    while (true) {
        const int value = readChoice(prompt);
        if (value > 0) return value;
        std::cout << "[ERROR] Masukkan angka lebih besar dari 0.\n";
    }
}

long long readMoney(const std::string& prompt) {
    while (true) {
        std::string input;
        std::cout << prompt;
        std::getline(std::cin, input);
        long long value = 0;
        if (!parseNumber(input, value, true)) {
            std::cout << "[ERROR] Masukkan nominal rupiah non-negatif, misalnya 10.000.000.\n";
        } else {
            return value;
        }
    }
}

bool confirmAction(const std::string& prompt) {
    while (true) {
        std::string input;
        std::cout << prompt << " (y/n): ";
        std::getline(std::cin, input);
        if (input == "y" || input == "Y") return true;
        if (input == "n" || input == "N") return false;
        std::cout << "[ERROR] Masukkan y untuk lanjut atau n untuk membatalkan.\n";
    }
}

std::string formatMoney(long long value) {
    std::string digits = std::to_string(value);
    for (int position = static_cast<int>(digits.size()) - 3; position > 0; position -= 3) {
        digits.insert(static_cast<size_t>(position), ".");
    }
    return digits;
}

long long percentage(long long amount, int percent) {
    return (amount / 100) * percent + ((amount % 100) * percent) / 100;
}

bool calculateFinancials(long long target, long long sponsor, int slots,
                         long long& fee, long long& total, long long& prizePool) {
    if (slots <= 0) return false;
    fee = 0;
    total = sponsor;
    if (sponsor < target) {
        const long long shortfall = target - sponsor;
        fee = shortfall / slots;
        if (shortfall % slots != 0) ++fee;
        if (fee > (std::numeric_limits<long long>::max() - sponsor) / slots) return false;
        total = sponsor + fee * slots;
    }
    prizePool = percentage(total, 80);
    return true;
}

long long grossBudget(const Tournament& tournament) {
    const long long fee = tournament.getRegistrationFee();
    const long long sponsor = tournament.getSponsorAmount();
    const int slots = tournament.getMaxSlots();
    if (fee < 0 || sponsor < 0 || slots < 0 ||
        (slots > 0 && fee > (std::numeric_limits<long long>::max() - sponsor) / slots)) {
        return -1;
    }
    return sponsor + fee * slots;
}

bool hasTournamentResults(const Tournament& tournament) {
    return tournament.getFirstPlace() != "-" || tournament.getSecondPlace() != "-" ||
           tournament.getThirdPlace() != "-";
}

std::string accountPath(const std::string& username) {
    return "data/accounts/" + username + ".csv";
}

std::string todayDate() {
    const std::time_t now = std::time(NULL);
    const std::tm* local = std::localtime(&now);
    if (local == NULL) return "";
    char buffer[11];
    if (std::strftime(buffer, sizeof(buffer), "%d-%m-%Y", local) == 0) return "";
    return buffer;
}

std::string matchSchedule(const Tournament& tournament) {
    if (!tournament.hasDetailedFormat()) return "-";
    const std::string endDate = tournament.getFinishDate();
    if (endDate.empty() || endDate == "-" || endDate == tournament.getMainDate()) {
        return tournament.getMainDate();
    }
    return tournament.getMainDate() + " s/d " + endDate;
}

std::vector<RegisteredTeam> registeredTeams(const std::string& tournamentId) {
    const std::vector<std::string> lines = FileManager::readFile("data/participants.csv");
    std::vector<RegisteredTeam> teams;
    for (const std::string& line : lines) {
        const std::vector<std::string> columns = splitCsv(line);
        if (columns.size() >= 4 && columns[0] == tournamentId) {
            RegisteredTeam team;
            team.tournamentId = columns[0];
            team.tournamentName = columns[1];
            team.teamName = columns[2];
            team.username = columns[3];
            teams.push_back(team);
        }
    }
    return teams;
}

bool findTournament(const std::string& id, Tournament& result) {
    const std::vector<Tournament> tournaments = Tournament::loadTournaments();
    for (const Tournament& tournament : tournaments) {
        if (tournament.getId() == id) {
            result = tournament;
            return true;
        }
    }
    return false;
}

bool persistTournamentChange(const Tournament& updated) {
    std::vector<Tournament> tournaments = Tournament::loadTournaments();
    bool found = false;
    for (Tournament& tournament : tournaments) {
        if (tournament.getId() == updated.getId()) {
            tournament = updated;
            found = true;
            break;
        }
    }
    if (!found) {
        std::cout << "[ERROR] Turnamen tidak ditemukan saat menyimpan perubahan.\n";
        return false;
    }
    if (!Tournament::updateAllTournaments(tournaments)) {
        std::cout << "[ERROR] Gagal menyimpan perubahan ke data/tournament.csv.\n";
        return false;
    }

    const std::string path = accountPath(updated.getOrganizer());
    std::vector<std::string> lines = FileManager::readFile(path);
    bool accountRowFound = false;
    for (size_t i = 3; i < lines.size(); ++i) {
        const std::vector<std::string> columns = splitCsv(lines[i]);
        if (columns.size() > 1 && columns[1] == updated.getId()) {
            lines[i] = updated.toAccountCsvRow();
            accountRowFound = true;
            break;
        }
    }
    if (!accountRowFound) {
        std::cout << "[ERROR] Perubahan tersimpan secara global, tetapi baris turnamen "
                  << "tidak ditemukan di " << path << ".\n";
        return false;
    }
    if (!FileManager::writeAll(path, lines)) {
        std::cout << "[ERROR] Perubahan tersimpan secara global, tetapi gagal memperbarui "
                  << path << ".\n";
        return false;
    }
    return true;
}

bool removeAccountTournament(const std::string& organizer, const std::string& tournamentId) {
    const std::string path = accountPath(organizer);
    std::vector<std::string> lines = FileManager::readFile(path);
    if (lines.size() < 3) return false;

    std::vector<std::string> updatedLines;
    bool removed = false;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i >= 3) {
            const std::vector<std::string> columns = splitCsv(lines[i]);
            if (columns.size() > 1 && columns[1] == tournamentId) {
                removed = true;
                continue;
            }
        }
        updatedLines.push_back(lines[i]);
    }
    return removed && FileManager::writeAll(path, updatedLines);
}

bool updateParticipantHistories(const Tournament& tournament,
                                const std::vector<RegisteredTeam>& teams,
                                const std::vector<std::string>& winners,
                                const std::vector<long long>& prizes) {
    std::map<std::string, std::vector<std::string> > accountFiles;
    std::map<std::string, bool> accountChanged;
    const std::string schedule = matchSchedule(tournament);

    for (const RegisteredTeam& team : teams) {
        const std::string path = accountPath(team.username);
        if (accountFiles.find(path) == accountFiles.end()) {
            accountFiles[path] = FileManager::readFile(path);
            accountChanged[path] = false;
        }
        std::vector<std::string>& lines = accountFiles[path];
        if (lines.size() < 3) {
            std::cout << "[ERROR] Riwayat akun peserta tidak dapat dibaca: " << path << ".\n";
            return false;
        }

        bool historyFound = false;
        for (size_t i = 3; i < lines.size(); ++i) {
            std::vector<std::string> columns = splitCsv(lines[i]);
            if (columns.size() < 8 || columns[1] != tournament.getName() ||
                columns[2] != tournament.getGame() || columns[3] != schedule ||
                columns[4] != team.teamName) {
                continue;
            }

            columns[5] = "-";
            columns[6] = "0";
            for (size_t place = 0; place < winners.size() && place < 3; ++place) {
                if (winners[place] == team.teamName && winners[place] != "-") {
                    columns[5] = std::to_string(place + 1);
                    columns[6] = formatMoney(prizes[place]);
                    break;
                }
            }
            lines[i] = joinCsv(columns);
            accountChanged[path] = true;
            historyFound = true;
            break;
        }
        if (!historyFound) {
            std::cout << "[ERROR] Riwayat tim \"" << team.teamName
                      << "\" tidak ditemukan pada akun " << team.username << ".csv.\n";
            return false;
        }
    }

    for (std::map<std::string, std::vector<std::string> >::const_iterator it = accountFiles.begin();
         it != accountFiles.end(); ++it) {
        if (accountChanged[it->first] && !FileManager::writeAll(it->first, it->second)) {
            std::cout << "[ERROR] Gagal menyimpan riwayat peserta di " << it->first << ".\n";
            return false;
        }
    }
    return true;
}

bool updateParticipantHistoryDetails(const Tournament& previous,
                                     const Tournament& updated,
                                     const std::vector<RegisteredTeam>& teams) {
    std::map<std::string, std::vector<std::string> > accountFiles;
    std::map<std::string, bool> accountChanged;
    const std::string oldSchedule = matchSchedule(previous);
    const std::string newSchedule = matchSchedule(updated);

    for (const RegisteredTeam& team : teams) {
        const std::string path = accountPath(team.username);
        if (accountFiles.find(path) == accountFiles.end()) {
            accountFiles[path] = FileManager::readFile(path);
            accountChanged[path] = false;
        }
        std::vector<std::string>& lines = accountFiles[path];
        bool historyFound = false;
        for (size_t i = 3; i < lines.size(); ++i) {
            std::vector<std::string> columns = splitCsv(lines[i]);
            if (columns.size() < 8 || columns[1] != previous.getName() ||
                columns[2] != previous.getGame() || columns[3] != oldSchedule ||
                columns[4] != team.teamName) {
                continue;
            }
            columns[1] = updated.getName();
            columns[3] = newSchedule;
            lines[i] = joinCsv(columns);
            accountChanged[path] = true;
            historyFound = true;
            break;
        }
        if (!historyFound) {
            std::cout << "[ERROR] Riwayat tim \"" << team.teamName
                      << "\" tidak ditemukan saat menyinkronkan perubahan jadwal/nama.\n";
            return false;
        }
    }

    for (std::map<std::string, std::vector<std::string> >::const_iterator it = accountFiles.begin();
         it != accountFiles.end(); ++it) {
        if (accountChanged[it->first] && !FileManager::writeAll(it->first, it->second)) {
            std::cout << "[ERROR] Gagal memperbarui riwayat akun di " << it->first << ".\n";
            return false;
        }
    }
    return true;
}

bool removeParticipantHistory(const Tournament& tournament, const RegisteredTeam& team) {
    const std::string path = accountPath(team.username);
    std::vector<std::string> lines = FileManager::readFile(path);
    const std::string schedule = matchSchedule(tournament);
    bool removed = false;
    std::vector<std::string> updated;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i >= 3) {
            const std::vector<std::string> columns = splitCsv(lines[i]);
            if (columns.size() >= 8 && columns[1] == tournament.getName() &&
                columns[2] == tournament.getGame() && columns[3] == schedule &&
                columns[4] == team.teamName) {
                removed = true;
                continue;
            }
        }
        updated.push_back(lines[i]);
    }
    return removed && FileManager::writeAll(path, updated);
}
}

void Organizer::showMenu() {
    int choice = 0;
    while (choice != 4 && !username.empty()) {
        std::cout << "\n========================================\n";
        std::cout << "      MENU PENYELENGGARA (ADMIN)        \n";
        std::cout << "========================================\n";
        std::cout << "1. Buat Turnamen\n";
        std::cout << "2. Lihat Turnamen\n";
        std::cout << "3. Profile\n";
        std::cout << "4. Log Out\n";
        choice = readChoice("Pilih opsi (1-4): ");

        switch (choice) {
            case 1: createTournament(); break;
            case 2: viewTournaments(); break;
            case 3: profile(); break;
            case 4: std::cout << "Logging out dari akun admin...\n"; break;
            default: std::cout << "[ERROR] Pilihan tidak valid. Pilih angka 1 sampai 4.\n";
        }
    }
}

void Organizer::createTournament() {
    std::cout << "\n--- BUAT TURNAMEN ---\n";
    const std::string id = readCsvField("Masukkan ID Turnamen: ");
    const std::vector<Tournament> existingTournaments = Tournament::loadTournaments();
    for (const Tournament& tournament : existingTournaments) {
        if (tournament.getId() == id) {
            std::cout << "[GAGAL] ID turnamen sudah digunakan.\n";
            return;
        }
    }

    const std::string name = readCsvField("Nama Turnamen: ");
    const std::string game = readCsvField("Game: ");
    const int maxSlots = readPositiveInteger("Slot tim: ");
    std::string venue = readOptionalCsvField(
        "Venue (Enter untuk Online; lokasi offline contoh: Samarinda - Gor Segiri): ");
    if (venue.empty()) {
        venue = "Online";
    } else if (venue.compare(0, 10, "(Offline) ") != 0) {
        if (venue.compare(0, 9, "(Offline)") == 0) venue = "(Offline) " + venue.substr(9);
        else venue = "(Offline) " + venue;
    }

    std::string registrationOpen;
    std::string registrationClose;
    std::string mainDate;
    std::string finishDate;
    while (true) {
        registrationOpen = readCsvField("Tgl Open Registrasi (DD-MM-YYYY): ");
        if (Tournament::isValidDate(registrationOpen)) break;
        std::cout << "[ERROR] Tanggal harus valid dan menggunakan format DD-MM-YYYY.\n";
    }
    while (true) {
        registrationClose = readCsvField("Tgl Close Registrasi (DD-MM-YYYY): ");
        if (!Tournament::isValidDate(registrationClose)) {
            std::cout << "[ERROR] Tanggal harus valid dan menggunakan format DD-MM-YYYY.\n";
        } else if (Tournament::compareDates(registrationOpen, registrationClose) > 0) {
            std::cout << "[ERROR] Tgl Close Registrasi tidak boleh sebelum Tgl Open Registrasi.\n";
        } else {
            break;
        }
    }
    while (true) {
        mainDate = readCsvField("Tgl Main (DD-MM-YYYY): ");
        if (!Tournament::isValidDate(mainDate)) {
            std::cout << "[ERROR] Tanggal harus valid dan menggunakan format DD-MM-YYYY.\n";
        } else if (Tournament::compareDates(registrationClose, mainDate) > 0) {
            std::cout << "[ERROR] Tgl Main tidak boleh sebelum Tgl Close Registrasi.\n";
        } else {
            break;
        }
    }
    while (true) {
        finishDate = readOptionalCsvField(
            "Tgl Selesai (DD-MM-YYYY; kosongkan jika sama dengan tgl main): ");
        if (finishDate.empty()) {
            finishDate = "-";
            break;
        }
        if (!Tournament::isValidDate(finishDate)) {
            std::cout << "[ERROR] Tanggal harus valid dan menggunakan format DD-MM-YYYY.\n";
        } else if (Tournament::compareDates(mainDate, finishDate) > 0) {
            std::cout << "[ERROR] Tgl Selesai tidak boleh sebelum Tgl Main.\n";
        } else {
            if (Tournament::compareDates(mainDate, finishDate) == 0) finishDate = "-";
            break;
        }
    }
    std::string rules = readOptionalCsvField("Rules Turnamen (Enter untuk default '-'): ");
    if (rules.empty()) rules = "-";

    const long long targetBudget = readMoney("Target Anggaran (Rp): ");
    const long long sponsorAmount = readMoney("Dana Sponsor (Rp): ");
    long long registrationFee = 0;
    long long totalBudget = 0;
    long long prizePool = 0;
    if (!calculateFinancials(targetBudget, sponsorAmount, maxSlots,
                            registrationFee, totalBudget, prizePool)) {
        std::cout << "[GAGAL] Total dana melampaui batas nominal yang dapat dihitung.\n";
        return;
    }

    const std::string path = accountPath(username);
    const std::vector<std::string> accountLines = FileManager::readFile(path);
    if (accountLines.size() < 3) {
        std::cout << "[GAGAL] File akun admin tidak ditemukan atau formatnya tidak lengkap: "
                  << path << "\n";
        return;
    }

    const long long committeeShare = totalBudget - prizePool;
    const long long firstPrize = percentage(prizePool, 50);
    const long long secondPrize = percentage(prizePool, 30);
    const long long thirdPrize = prizePool - firstPrize - secondPrize;
    std::cout << "\n--- RINGKASAN RENCANA TURNAMEN ---\n";
    std::cout << "Turnamen                 : " << name << " (" << id << ")\n";
    std::cout << "Venue                    : " << venue << "\n";
    std::cout << "Rules                    : " << rules << "\n";
    std::cout << "Total Anggaran Terbaru   : Rp" << formatMoney(totalBudget) << "\n";
    std::cout << "Potongan Panitia (20%)   : Rp" << formatMoney(committeeShare) << "\n";
    std::cout << "Fee Registrasi           : "
              << (registrationFee == 0 ? "-" : "Rp" + formatMoney(registrationFee)) << "\n";
    std::cout << "Prizepool                : Rp" << formatMoney(prizePool) << "\n";
    std::cout << "#1 50%: Rp" << formatMoney(firstPrize)
              << " | #2 30%: Rp" << formatMoney(secondPrize)
              << " | #3 20%: Rp" << formatMoney(thirdPrize) << "\n";
    if (!confirmAction("Lanjutkan membuat turnamen ini?")) {
        std::cout << "Pembuatan turnamen dibatalkan.\n";
        return;
    }

    Tournament tournament(id, name, game, maxSlots, venue,
                          registrationOpen, registrationClose, mainDate, finishDate,
                          username, targetBudget, sponsorAmount, registrationFee,
                          prizePool, "Closed", "-", "-", "-", rules);
    if (!Tournament::saveTournament(tournament)) {
        std::cout << "[GAGAL] Data turnamen tidak berhasil disimpan ke data/tournament.csv.\n";
        return;
    }
    if (!FileManager::appendToFile(path, tournament.toAccountCsvRow())) {
        std::cout << "[GAGAL] Turnamen tersimpan secara global, tetapi gagal ditambahkan ke "
                  << path << ".\n";
        return;
    }

    Tournament::refreshStatuses();
    std::cout << "\n[SUKSES] Turnamen \"" << name << "\" berhasil dibuat.\n";
    std::cout << "ID: " << id << " | Status: ";
    Tournament saved;
    if (findTournament(id, saved)) std::cout << saved.getStatus() << "\n";
    std::cout << "Target Anggaran: Rp" << formatMoney(targetBudget)
              << " | Dana Sponsor: Rp" << formatMoney(sponsorAmount) << "\n";
    std::cout << "Total Anggaran: Rp" << formatMoney(totalBudget)
              << " | Potongan Panitia: Rp" << formatMoney(committeeShare) << "\n";
    std::cout << "Fee: " << (registrationFee == 0 ? "-" : "Rp" + formatMoney(registrationFee))
              << " | Prizepool: Rp" << formatMoney(prizePool) << "\n";
    std::cout << "Tekan Enter untuk kembali...";
    std::string pause;
    std::getline(std::cin, pause);
}

void Organizer::viewTournaments() {
    int choice = 0;
    while (choice != 3) {
        std::cout << "\n--- LIHAT TURNAMEN ---\n";
        std::cout << "1. Lihat Semua Turnamen Terbaru\n";
        std::cout << "2. Turnamen Anda\n";
        std::cout << "3. Kembali ke Menu Utama\n";
        choice = readChoice("Pilih (1-3): ");
        if (choice == 1) viewAllTournaments();
        else if (choice == 2) viewMyTournaments();
        else if (choice != 3) std::cout << "[ERROR] Pilihan tidak valid.\n";
    }
}

void Organizer::viewAllTournaments() {
    Tournament::refreshStatuses();
    while (true) {
        const std::vector<Tournament> tournaments = Tournament::loadTournaments();
        std::cout << "\n--- SEMUA TURNAMEN (PALING BARU DI BAWAH) ---\n";
        if (tournaments.empty()) {
            std::cout << "Belum ada turnamen yang terdaftar.\n";
            return;
        }
        const std::vector<size_t> widths = {8, 22, 14, 9, 24, 24};
        printTableHeader({"ID", "Nama Turnamen", "Game", "Slot", "Jadwal Main", "Status"},
                         widths);
        for (size_t i = 0; i < tournaments.size(); ++i) {
            const Tournament& tournament = tournaments[i];
            const std::vector<RegisteredTeam> teams = registeredTeams(tournament.getId());
            printTableRow({tournament.getId(), tournament.getName(), tournament.getGame(),
                           std::to_string(teams.size()) + "/" +
                               std::to_string(tournament.getMaxSlots()),
                           matchSchedule(tournament), tournament.getStatus()}, widths);
        }
        printTableFooter(widths);

        const std::string id = readOptionalCsvField(
            "Input ID Turnamen untuk detail, atau kosongkan + Enter untuk kembali: ");
        if (id.empty()) return;

        bool found = false;
        for (const Tournament& tournament : tournaments) {
            if (tournament.getId() == id) {
                viewTournamentSummary(tournament);
                found = true;
                break;
            }
        }
        if (!found) std::cout << "[ERROR] ID turnamen tidak ditemukan.\n";
    }
}

void Organizer::viewTournamentSummary(const Tournament& tournament) {
    const std::vector<RegisteredTeam> teams = registeredTeams(tournament.getId());
    std::cout << "\n--- DETAIL SINGKAT TURNAMEN ---\n";
    std::cout << "ID Turnamen       : " << tournament.getId() << "\n";
    std::cout << "Nama Turnamen     : " << tournament.getName() << "\n";
    std::cout << "Registrasi        : " << tournament.getRegistrationOpen()
              << " s/d " << tournament.getRegistrationClose() << "\n";
    std::cout << "Tanggal Main      : " << matchSchedule(tournament) << "\n";
    std::cout << "Penyelenggara     : " << tournament.getOrganizer() << "\n";
    std::cout << "Slot Tim          : " << teams.size() << "/" << tournament.getMaxSlots() << "\n";
    std::cout << "Prizepool         : Rp" << formatMoney(tournament.getPrizePool()) << "\n";
    std::cout << "Fee Registrasi    : "
              << (tournament.getRegistrationFee() == 0
                      ? "-"
                      : "Rp" + formatMoney(tournament.getRegistrationFee())) << "\n";
    std::cout << "Tim Berpartisipasi:\n";
    const std::vector<size_t> widths = {5, 32};
    printTableHeader({"No.", "Nama Tim"}, widths);
    for (size_t i = 0; i < teams.size(); ++i) {
        printTableRow({std::to_string(i + 1), teams[i].teamName}, widths);
    }
    if (teams.empty()) printTableRow({"-", "Belum ada tim"}, widths);
    printTableFooter(widths);
    std::cout << "Tekan Enter untuk kembali ke daftar semua turnamen...";
    std::string pause;
    std::getline(std::cin, pause);
}

void Organizer::viewMyTournaments() {
    while (true) {
        Tournament::refreshStatuses();
        const std::vector<Tournament> allTournaments = Tournament::loadTournaments();
        std::vector<Tournament> mine;
        long long revenue = 0;
        bool revenueValid = true;
        std::cout << "\n--- TURNAMEN ANDA ---\n";
        const std::vector<size_t> widths = {8, 22, 14, 9, 24, 24};
        printTableHeader({"ID", "Nama Turnamen", "Game", "Slot", "Jadwal Main", "Status"},
                         widths);
        for (const Tournament& tournament : allTournaments) {
            if (tournament.getOrganizer() != username) continue;
            mine.push_back(tournament);
            const long long gross = grossBudget(tournament);
            if (tournament.getStatus() == "Selesai" && hasTournamentResults(tournament)) {
                if (gross < 0 || tournament.getPrizePool() > gross ||
                    revenue > std::numeric_limits<long long>::max() -
                                  (gross - tournament.getPrizePool())) {
                    revenueValid = false;
                } else {
                    revenue += gross - tournament.getPrizePool();
                }
            }
            const std::vector<RegisteredTeam> teams = registeredTeams(tournament.getId());
            printTableRow({tournament.getId(), tournament.getName(), tournament.getGame(),
                           std::to_string(teams.size()) + "/" +
                               std::to_string(tournament.getMaxSlots()),
                           matchSchedule(tournament), tournament.getStatus()}, widths);
        }
        printTableFooter(widths);
        if (mine.empty()) std::cout << "Anda belum membuat turnamen.\n";
        if (revenueValid) std::cout << "Total revenue turnamen selesai: Rp"
                                    << formatMoney(revenue) << "\n";
        else std::cout << "[ERROR] Revenue tidak dapat dihitung karena data dana tidak valid.\n";

        std::cout << "1. Lihat Detail Turnamen\n";
        std::cout << "2. Kembali ke Turnamen\n";
        const int choice = readChoice("Pilih (1-2): ");
        if (choice == 2) return;
        if (choice != 1) {
            std::cout << "[ERROR] Pilihan tidak valid.\n";
            continue;
        }

        const std::string id = readOptionalCsvField("Input ID Turnamen (kosongkan untuk kembali): ");
        if (id.empty()) continue;
        bool owned = false;
        for (const Tournament& tournament : mine) {
            if (tournament.getId() == id) owned = true;
        }
        if (!owned) {
            std::cout << "[ERROR] Turnamen tidak ditemukan di daftar Anda.\n";
            continue;
        }
        viewTournamentDetail(id);
    }
}

void Organizer::viewTournamentDetail(const std::string& tournamentId) {
    while (true) {
        Tournament::refreshStatuses();
        Tournament tournament;
        if (!findTournament(tournamentId, tournament) || tournament.getOrganizer() != username) {
            std::cout << "[ERROR] Turnamen Anda tidak ditemukan.\n";
            return;
        }

        const std::vector<RegisteredTeam> teams = registeredTeams(tournamentId);
        const long long gross = grossBudget(tournament);
        const bool canComplete = tournament.getStatus() != "Selesai" &&
                                 !hasTournamentResults(tournament) &&
                                 todayDate() == tournament.getMainDate();

        std::cout << "\n--- DETAIL TURNAMEN ADMIN ---\n";
        std::cout << "ID Turnamen            : " << tournament.getId() << "\n";
        std::cout << "Nama Turnamen          : " << tournament.getName() << "\n";
        std::cout << "Game                   : " << tournament.getGame() << "\n";
        std::cout << "Venue                  : " << tournament.getVenue() << "\n";
        std::cout << "Rules                  : " << tournament.getRules() << "\n";
        std::cout << "Jadwal Registrasi      : " << tournament.getRegistrationOpen()
                  << " s/d " << tournament.getRegistrationClose() << "\n";
        std::cout << "Jadwal Main            : " << matchSchedule(tournament) << "\n";
        std::cout << "Penyelenggara          : " << tournament.getOrganizer() << "\n";
        std::cout << "Slot                   : " << teams.size() << "/"
                  << tournament.getMaxSlots() << "\n";
        std::cout << "Target Anggaran        : Rp"
                  << formatMoney(tournament.getTargetBudget()) << "\n";
        std::cout << "Dana Sponsor           : Rp"
                  << formatMoney(tournament.getSponsorAmount()) << "\n";
        if (gross >= 0) {
            std::cout << "Total Anggaran Terbaru : Rp" << formatMoney(gross) << "\n";
            std::cout << "Potongan Panitia       : Rp"
                      << formatMoney(gross - tournament.getPrizePool()) << "\n";
        } else {
            std::cout << "[ERROR] Total anggaran tidak dapat dihitung dari data yang tersimpan.\n";
        }
        std::cout << "Fee Registrasi         : "
                  << (tournament.getRegistrationFee() == 0
                          ? "-"
                          : "Rp" + formatMoney(tournament.getRegistrationFee())) << "\n";
        std::cout << "Prizepool              : Rp"
                  << formatMoney(tournament.getPrizePool()) << "\n";
        std::cout << "Status                 : " << tournament.getStatus() << "\n";
        std::cout << "Distribusi Juara:\n";
        const std::vector<size_t> prizeWidths = {6, 30, 18};
        printTableHeader({"Posisi", "Nama Tim", "Prize"}, prizeWidths);
        const long long firstPrize = percentage(tournament.getPrizePool(), 50);
        const long long secondPrize = percentage(tournament.getPrizePool(), 30);
        const long long thirdPrize = tournament.getPrizePool() - firstPrize - secondPrize;
        printTableRow({"1", tournament.getFirstPlace(),
                       "Rp" + formatMoney(firstPrize)}, prizeWidths);
        printTableRow({"2", tournament.getSecondPlace(),
                       "Rp" + formatMoney(secondPrize)}, prizeWidths);
        printTableRow({"3", tournament.getThirdPlace(),
                       "Rp" + formatMoney(thirdPrize)}, prizeWidths);
        printTableFooter(prizeWidths);
        std::cout << "Daftar Tim:\n";
        const std::vector<size_t> teamWidths = {5, 30, 22};
        printTableHeader({"No.", "Nama Tim", "Leader"}, teamWidths);
        for (size_t i = 0; i < teams.size(); ++i) {
            printTableRow({std::to_string(i + 1), teams[i].teamName,
                           teams[i].username}, teamWidths);
        }
        if (teams.empty()) printTableRow({"-", "Belum ada tim", "-"}, teamWidths);
        printTableFooter(teamWidths);

        std::cout << "\n1. Edit Turnamen\n";
        std::cout << "2. Hapus Tim\n";
        if (canComplete) std::cout << "3. Selesaikan Turnamen\n";
        std::cout << "4. Hapus Turnamen\n";
        std::cout << "5. Kembali ke Turnamen Anda\n";
        const int choice = readChoice("Pilih (1-5): ");
        if (choice == 1) editTournament(tournamentId);
        else if (choice == 2) removeTeam(tournamentId);
        else if (choice == 3 && canComplete) {
            completeTournament(tournamentId);
            Tournament afterCompletion;
            if (findTournament(tournamentId, afterCompletion) &&
                afterCompletion.getStatus() == "Selesai") {
                std::cout << "\nTekan Enter untuk kembali ke Turnamen Anda...";
                std::string pause;
                std::getline(std::cin, pause);
                return;
            }
        }
        else if (choice == 4) {
            deleteTournament(tournamentId);
            return;
        } else if (choice == 5) {
            return;
        } else {
            std::cout << "[ERROR] Pilihan tidak tersedia atau tidak valid.\n";
        }
    }
}

void Organizer::editTournament(const std::string& tournamentId) {
    Tournament tournament;
    if (!findTournament(tournamentId, tournament) || tournament.getOrganizer() != username) {
        std::cout << "[ERROR] Turnamen Anda tidak ditemukan.\n";
        return;
    }

    std::cout << "\n--- EDIT TURNAMEN " << tournamentId << " ---\n";
    std::cout << "1. Ubah Nama Turnamen\n";
    std::cout << "2. Ubah Jadwal Registrasi\n";
    std::cout << "3. Ubah Jadwal Main\n";
    std::cout << "4. Ubah Dana Sponsor\n";
    std::cout << "5. Kembali\n";
    const int choice = readChoice("Pilih (1-5): ");
    if (choice == 5) return;
    if (choice < 1 || choice > 4) {
        std::cout << "[ERROR] Pilihan tidak valid.\n";
        return;
    }

    Tournament updated = tournament;
    if (choice == 1) {
        updated.setName(readCsvField("Nama Turnamen Baru: "));
    } else if (choice == 2) {
        std::string openDate;
        std::string closeDate;
        while (true) {
            openDate = readCsvField("Tgl Open Registrasi Baru (DD-MM-YYYY): ");
            closeDate = readCsvField("Tgl Close Registrasi Baru (DD-MM-YYYY): ");
            if (!Tournament::isValidDate(openDate) || !Tournament::isValidDate(closeDate) ||
                Tournament::compareDates(openDate, closeDate) > 0 ||
                Tournament::compareDates(closeDate, tournament.getMainDate()) > 0) {
                std::cout << "[ERROR] Jadwal registrasi tidak valid atau melewati tanggal main.\n";
                continue;
            }
            break;
        }
        updated.setRegistrationDates(openDate, closeDate);
    } else if (choice == 3) {
        std::string startDate;
        std::string endDate;
        while (true) {
            startDate = readCsvField("Tgl Main Baru (DD-MM-YYYY): ");
            endDate = readOptionalCsvField(
                "Tgl Selesai Baru (DD-MM-YYYY; kosongkan jika sama dengan tgl main): ");
            if (endDate.empty()) endDate = "-";
            if (!Tournament::isValidDate(startDate) ||
                (endDate != "-" && !Tournament::isValidDate(endDate)) ||
                Tournament::compareDates(tournament.getRegistrationClose(), startDate) > 0 ||
                (endDate != "-" && Tournament::compareDates(startDate, endDate) > 0)) {
                std::cout << "[ERROR] Jadwal pertandingan tidak valid.\n";
                continue;
            }
            if (endDate != "-" && Tournament::compareDates(startDate, endDate) == 0) {
                endDate = "-";
            }
            break;
        }
        updated.setMatchDates(startDate, endDate);
    } else if (choice == 4) {
        if (!registeredTeams(tournamentId).empty()) {
            std::cout << "[GAGAL] Dana sponsor tidak dapat diubah setelah tim mendaftar.\n";
            return;
        }
        const long long sponsor = readMoney("Dana Sponsor Baru (Rp): ");
        long long fee = 0;
        long long gross = 0;
        long long pool = 0;
        if (!calculateFinancials(tournament.getTargetBudget(), sponsor,
                                 tournament.getMaxSlots(), fee, gross, pool)) {
            std::cout << "[GAGAL] Perhitungan dana melampaui batas nominal.\n";
            return;
        }
        updated.setSponsorAmount(sponsor);
        updated.setFinancials(fee, pool);
        std::cout << "Total Anggaran Terbaru: Rp" << formatMoney(gross) << "\n";
        std::cout << "Potongan Panitia (20%): Rp" << formatMoney(gross - pool) << "\n";
        std::cout << "Fee Registrasi: "
              << (fee == 0 ? "-" : "Rp" + formatMoney(fee)) << "\n";
        std::cout << "Prizepool: Rp" << formatMoney(pool) << "\n";
    }

    if (!confirmAction("Simpan perubahan turnamen?")) {
        std::cout << "Perubahan dibatalkan.\n";
        return;
    }
    if (persistTournamentChange(updated)) {
        if ((updated.getName() != tournament.getName() ||
             updated.getMainDate() != tournament.getMainDate() ||
             updated.getFinishDate() != tournament.getFinishDate()) &&
            !updateParticipantHistoryDetails(tournament, updated,
                                             registeredTeams(tournamentId))) {
            std::cout << "[ERROR] Perubahan turnamen tersimpan, tetapi riwayat sebagian tim "
                         "belum tersinkron.\n";
            return;
        }
        Tournament::refreshStatuses();
        std::cout << "[SUKSES] Data turnamen berhasil diperbarui.\n";
    }
}

void Organizer::removeTeam(const std::string& tournamentId) {
    Tournament tournament;
    if (!findTournament(tournamentId, tournament) || tournament.getOrganizer() != username) {
        std::cout << "[ERROR] Turnamen Anda tidak ditemukan.\n";
        return;
    }
    const std::vector<std::string> lines = FileManager::readFile("data/participants.csv");
    std::vector<size_t> lineIndexes;
    std::vector<RegisteredTeam> teams;
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::vector<std::string> columns = splitCsv(lines[i]);
        if (columns.size() >= 4 && columns[0] == tournamentId) {
            RegisteredTeam team;
            team.tournamentId = columns[0];
            team.tournamentName = columns[1];
            team.teamName = columns[2];
            team.username = columns[3];
            teams.push_back(team);
            lineIndexes.push_back(i);
        }
    }
    if (teams.empty()) {
        std::cout << "Belum ada tim yang terdaftar pada turnamen ini.\n";
        return;
    }

    std::cout << "\n--- PILIH TIM UNTUK DIHAPUS ---\n";
    const std::vector<size_t> widths = {5, 32, 24};
    printTableHeader({"No.", "Nama Tim", "Leader"}, widths);
    for (size_t i = 0; i < teams.size(); ++i) {
        printTableRow({std::to_string(i + 1), teams[i].teamName,
                       teams[i].username}, widths);
    }
    printTableFooter(widths);
    const int selected = readPositiveInteger("Nomor tim yang akan dihapus: ");
    if (static_cast<size_t>(selected) > teams.size()) {
        std::cout << "[ERROR] Nomor tim tidak ada dalam daftar.\n";
        return;
    }
    const RegisteredTeam& team = teams[static_cast<size_t>(selected - 1)];
    if (!confirmAction("Konfirmasi hapus tim \"" + team.teamName + "\"?")) {
        std::cout << "Penghapusan tim dibatalkan.\n";
        return;
    }

    std::vector<std::string> updated;
    const size_t removeIndex = lineIndexes[static_cast<size_t>(selected - 1)];
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i != removeIndex) updated.push_back(lines[i]);
    }
    if (!FileManager::writeAll("data/participants.csv", updated)) {
        std::cout << "[ERROR] Gagal menyimpan perubahan daftar peserta.\n";
        return;
    }
    if (!removeParticipantHistory(tournament, team)) {
        std::cout << "[PERINGATAN] Tim sudah dikeluarkan dari daftar aktif, tetapi riwayat "
                     "pendaftaran gagal dihapus dari akun peserta.\n";
    }
    Tournament::refreshStatuses();
    std::cout << "[SUKSES] Tim \"" << team.teamName << "\" berhasil dikeluarkan.\n";
}

void Organizer::completeTournament(const std::string& tournamentId) {
    Tournament tournament;
    if (!findTournament(tournamentId, tournament) || tournament.getOrganizer() != username) {
        std::cout << "[ERROR] Turnamen Anda tidak ditemukan.\n";
        return;
    }
    if (todayDate() != tournament.getMainDate()) {
        std::cout << "[GAGAL] Turnamen hanya dapat diselesaikan pada tanggal main.\n";
        return;
    }

    const std::vector<RegisteredTeam> teams = registeredTeams(tournamentId);
    if (teams.empty()) {
        std::cout << "[GAGAL] Tidak ada tim yang dapat diundi sebagai pemenang.\n";
        return;
    }
    std::vector<std::string> teamNames;
    for (const RegisteredTeam& team : teams) {
        if (team.teamName.empty() || team.teamName == "-") {
            std::cout << "[GAGAL] Nama tim kosong atau '-' tidak dapat dipakai sebagai hasil "
                         "turnamen.\n";
            return;
        }
        if (std::find(teamNames.begin(), teamNames.end(), team.teamName) != teamNames.end()) {
            std::cout << "[GAGAL] Terdapat nama tim duplikat. Ubah nama atau hapus salah satu "
                         "tim sebelum pengundian.\n";
            return;
        }
        teamNames.push_back(team.teamName);
    }
    const bool reuseExistingResults =
        tournament.getFirstPlace() != "-" || tournament.getSecondPlace() != "-" ||
        tournament.getThirdPlace() != "-";
    const std::string confirmation = reuseExistingResults
        ? "Turnamen sudah memiliki hasil. Lanjutkan sinkronisasi riwayat peserta?"
        : "Lanjutkan undian dan penyelesaian turnamen?";
    if (!confirmAction(confirmation)) {
        std::cout << "Penyelesaian turnamen dibatalkan.\n";
        return;
    }

    std::vector<std::string> winners(3, "-");
    if (reuseExistingResults) {
        winners[0] = tournament.getFirstPlace();
        winners[1] = tournament.getSecondPlace();
        winners[2] = tournament.getThirdPlace();
    } else {
        std::vector<std::string> shuffledTeams;
        for (const RegisteredTeam& team : teams) shuffledTeams.push_back(team.teamName);
        std::random_device randomDevice;
        std::mt19937 generator(randomDevice());
        std::shuffle(shuffledTeams.begin(), shuffledTeams.end(), generator);
        for (size_t i = 0; i < shuffledTeams.size() && i < winners.size(); ++i) {
            winners[i] = shuffledTeams[i];
        }
    }

    const long long pool = tournament.getPrizePool();
    std::vector<long long> prizes(3, 0);
    prizes[0] = percentage(pool, 50);
    prizes[1] = percentage(pool, 30);
    prizes[2] = pool - prizes[0] - prizes[1];

    if (!reuseExistingResults) {
        tournament.setWinners(winners[0], winners[1], winners[2]);
        tournament.setStatus("Selesai");
        if (!persistTournamentChange(tournament)) return;
    }
    if (!updateParticipantHistories(tournament, teams, winners, prizes)) {
        std::cout << "[ERROR] Hasil turnamen tersimpan, tetapi riwayat sebagian peserta "
                     "mungkin belum diperbarui. Jalankan sinkronisasi kembali dari menu ini.\n";
        return;
    }
    Tournament::refreshStatuses();
    std::cout << "[SUKSES] Turnamen selesai.\n";
    for (size_t i = 0; i < winners.size(); ++i) {
        if (winners[i] != "-") {
            std::cout << "#" << i + 1 << " " << winners[i]
                      << " | Prize: Rp" << formatMoney(prizes[i]) << "\n";
        }
    }
}

void Organizer::deleteTournament(const std::string& tournamentId) {
    Tournament tournament;
    if (!findTournament(tournamentId, tournament) || tournament.getOrganizer() != username) {
        std::cout << "[ERROR] Turnamen Anda tidak ditemukan.\n";
        return;
    }
    if (!confirmAction("Hapus turnamen \"" + tournament.getName() + "\" dari data admin?")) {
        std::cout << "Penghapusan turnamen dibatalkan.\n";
        return;
    }

    std::vector<Tournament> tournaments = Tournament::loadTournaments();
    std::vector<Tournament> updated;
    for (const Tournament& item : tournaments) {
        if (item.getId() != tournamentId) updated.push_back(item);
    }
    if (!Tournament::updateAllTournaments(updated)) {
        std::cout << "[ERROR] Gagal menghapus data turnamen secara global.\n";
        return;
    }

    if (!removeAccountTournament(username, tournamentId)) {
        std::cout << "[PERINGATAN] Turnamen terhapus secara global, tetapi baris akun admin "
                     "gagal diperbarui.\n";
    }
    const std::vector<std::string> participantLines = FileManager::readFile("data/participants.csv");
    std::vector<std::string> retainedParticipants;
    for (const std::string& line : participantLines) {
        const std::vector<std::string> columns = splitCsv(line);
        if (columns.empty() || columns[0] != tournamentId) retainedParticipants.push_back(line);
    }
    if (!FileManager::writeAll("data/participants.csv", retainedParticipants)) {
        std::cout << "[PERINGATAN] Turnamen terhapus, tetapi daftar tim aktif gagal dibersihkan.\n";
    }
    std::cout << "[SUKSES] Turnamen dan daftar tim aktif dihapus. Riwayat akun peserta tetap tersimpan.\n";
}

void Organizer::profile() {
    int choice = 0;
    while (choice != 4 && !username.empty()) {
        const std::vector<Tournament> tournaments = Tournament::loadTournaments();
        int createdCount = 0;
        long long revenue = 0;
        bool revenueValid = true;
        for (const Tournament& tournament : tournaments) {
            if (tournament.getOrganizer() != username) continue;
            ++createdCount;
            if (tournament.getStatus() == "Selesai" && hasTournamentResults(tournament)) {
                const long long gross = grossBudget(tournament);
                if (gross < 0 || tournament.getPrizePool() > gross ||
                    gross - tournament.getPrizePool() >
                        std::numeric_limits<long long>::max() - revenue) {
                    revenueValid = false;
                } else {
                    revenue += gross - tournament.getPrizePool();
                }
            }
        }

        std::cout << "\n--- PROFILE ADMIN ---\n";
        std::cout << "Username                  : " << username << "\n";
        std::cout << "Total turnamen dibuat     : " << createdCount << "\n";
        if (revenueValid) std::cout << "Revenue dari turnamen selesai: Rp"
                                    << formatMoney(revenue) << "\n";
        else std::cout << "[ERROR] Total revenue tidak dapat dihitung dari data yang tersimpan.\n";
        std::cout << "1. Ubah Nama\n";
        std::cout << "2. Ubah Password\n";
        std::cout << "3. Hapus Akun\n";
        std::cout << "4. Kembali\n";
        choice = readChoice("Pilih (1-4): ");
        if (choice == 1) changeUsername();
        else if (choice == 2) changePassword();
        else if (choice == 3) deleteAccount();
        else if (choice != 4) std::cout << "[ERROR] Pilihan tidak valid.\n";
    }
}

void Organizer::changeUsername() {
    const std::string oldUsername = username;
    std::string newUsername;
    while (true) {
        newUsername = readCsvField("Username Baru: ");
        bool valid = true;
        for (char ch : newUsername) {
            const unsigned char value = static_cast<unsigned char>(ch);
            if (!std::isalnum(value) && ch != '_' && ch != '-' && ch != '.') {
                valid = false;
                break;
            }
        }
        if (valid) break;
        std::cout << "[ERROR] Username hanya boleh berisi huruf, angka, titik, garis bawah, "
                     "atau tanda hubung.\n";
    }
    for (char& ch : newUsername) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    if (newUsername == oldUsername) {
        std::cout << "Username baru sama dengan username saat ini.\n";
        return;
    }
    const std::string oldPath = accountPath(oldUsername);
    const std::string newPath = accountPath(newUsername);
    std::ifstream oldAccount(oldPath.c_str());
    if (!oldAccount.good()) {
        std::cout << "[ERROR] File akun saat ini tidak ditemukan: " << oldPath << ".\n";
        return;
    }
    oldAccount.close();
    std::ifstream newAccount(newPath.c_str());
    if (newAccount.good()) {
        std::cout << "[GAGAL] Username tersebut sudah digunakan.\n";
        return;
    }
    newAccount.close();
    if (!confirmAction("Ubah username dari \"" + oldUsername + "\" menjadi \"" +
                       newUsername + "\"?")) {
        std::cout << "Perubahan username dibatalkan.\n";
        return;
    }
    if (std::rename(oldPath.c_str(), newPath.c_str()) != 0) {
        std::cout << "[ERROR] Gagal mengganti nama file akun.\n";
        return;
    }

    bool referencesSaved = true;
    std::vector<Tournament> tournaments = Tournament::loadTournaments();
    bool tournamentOwnerChanged = false;
    for (Tournament& tournament : tournaments) {
        if (tournament.getOrganizer() == oldUsername) {
            tournament.setOrganizer(newUsername);
            tournamentOwnerChanged = true;
        }
    }
    if (tournamentOwnerChanged && !Tournament::updateAllTournaments(tournaments)) {
        referencesSaved = false;
        std::cout << "[ERROR] Gagal memperbarui nama penyelenggara di data/tournament.csv.\n";
    }

    std::vector<std::string> accountLines = FileManager::readFile(newPath);
    for (size_t i = 1; i < accountLines.size(); ++i) {
        std::vector<std::string> columns = splitCsv(accountLines[i]);
        if (columns.size() > 10 && columns[10] == oldUsername) {
            columns[10] = newUsername;
            accountLines[i] = joinCsv(columns);
        }
    }
    if (!FileManager::writeAll(newPath, accountLines)) {
        referencesSaved = false;
        std::cout << "[ERROR] Gagal memperbarui data penyelenggara di file akun.\n";
    }

    const std::vector<std::string> participantLines = FileManager::readFile("data/participants.csv");
    std::vector<std::string> updatedParticipants;
    for (const std::string& line : participantLines) {
        std::vector<std::string> columns = splitCsv(line);
        if (columns.size() >= 4 && columns[3] == oldUsername) {
            columns[3] = newUsername;
            updatedParticipants.push_back(joinCsv(columns));
        } else {
            updatedParticipants.push_back(line);
        }
    }
    if (!FileManager::writeAll("data/participants.csv", updatedParticipants)) {
        referencesSaved = false;
        std::cout << "[ERROR] Gagal memperbarui username pada daftar tim aktif.\n";
    }

    username = newUsername;
    if (referencesSaved) {
        Tournament::refreshStatuses();
        std::cout << "[SUKSES] Username berhasil diubah menjadi \"" << username << "\".\n";
    } else {
        std::cout << "[PERINGATAN] File akun sudah berganti nama; beberapa referensi belum "
                     "berhasil diperbarui. Periksa pesan error di atas.\n";
    }
}

void Organizer::changePassword() {
    const std::string path = accountPath(username);
    std::vector<std::string> lines = FileManager::readFile(path);
    if (lines.size() < 2) {
        std::cout << "[ERROR] File akun tidak ditemukan atau formatnya tidak lengkap.\n";
        return;
    }

    std::string oldPassword;
    std::cout << "Masukkan Password Lama: ";
    std::getline(std::cin, oldPassword);
    std::vector<std::string> passwordRow = splitCsv(lines[1]);
    if (passwordRow.empty() || passwordRow[0] != oldPassword) {
        std::cout << "[GAGAL] Password lama salah.\n";
        return;
    }

    std::string newPassword;
    std::string confirmPassword;
    std::cout << "Masukkan Password Baru: ";
    std::getline(std::cin, newPassword);
    std::cout << "Konfirmasi Password Baru: ";
    std::getline(std::cin, confirmPassword);
    if (newPassword.empty() || newPassword.find(',') != std::string::npos ||
        newPassword != confirmPassword) {
        std::cout << "[GAGAL] Password kosong, mengandung koma, atau konfirmasi tidak cocok.\n";
        return;
    }
    if (!confirmAction("Simpan perubahan password?")) {
        std::cout << "Perubahan password dibatalkan.\n";
        return;
    }

    passwordRow[0] = newPassword;
    lines[1] = joinCsv(passwordRow);
    if (!FileManager::writeAll(path, lines)) {
        std::cout << "[ERROR] Password tidak berhasil disimpan.\n";
        return;
    }
    password = newPassword;
    std::cout << "[SUKSES] Password berhasil diubah.\n";
}

void Organizer::deleteAccount() {
    const std::vector<Tournament> tournaments = Tournament::loadTournaments();
    for (const Tournament& tournament : tournaments) {
        if (tournament.getOrganizer() == username) {
            std::cout << "[GAGAL] Akun tidak dapat dihapus selama masih memiliki turnamen. "
                         "Hapus turnamen milik akun ini terlebih dahulu.\n";
            return;
        }
    }

    const std::string path = accountPath(username);
    const std::vector<std::string> lines = FileManager::readFile(path);
    if (lines.size() < 2) {
        std::cout << "[ERROR] File akun tidak ditemukan atau formatnya tidak lengkap.\n";
        return;
    }
    std::string confirmPassword;
    std::cout << "Masukkan Password untuk konfirmasi: ";
    std::getline(std::cin, confirmPassword);
    const std::vector<std::string> passwordRow = splitCsv(lines[1]);
    if (passwordRow.empty() || passwordRow[0] != confirmPassword) {
        std::cout << "[GAGAL] Password salah. Akun tidak dihapus.\n";
        return;
    }
    if (!confirmAction("Hapus akun \"" + username + "\" secara permanen?")) {
        std::cout << "Penghapusan akun dibatalkan.\n";
        return;
    }
    if (std::remove(path.c_str()) != 0) {
        std::cout << "[ERROR] Gagal menghapus file akun " << path << ".\n";
        return;
    }
    std::cout << "[SUKSES] Akun berhasil dihapus. Sesi admin dihentikan.\n";
    username.clear();
}
