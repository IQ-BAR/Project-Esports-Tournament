#include "header/Participant.h"
#include "header/Tournament.h"
#include "header/FileManager.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cstdio>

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
            std::cout << "\n1. Daftar Turnamen\n2. Kembali\n";
            if (readChoice("Pilih (1-2): ") == 1) {
                registerTournament();
            }
        } else if (choice == 2) {
            viewJoinedTournaments();
        } else if (choice != 3) {
            std::cout << "[ERROR] Pilihan salah!\n";
        }
    }
}

void Participant::viewOpenTournaments() {
    std::vector<std::string> lines = FileManager::readFile("data/tournament.csv");
    std::vector<std::string> pLines = FileManager::readFile("data/participants.csv");

    std::cout << "\n--------------------------------------------------------------------------------------------------------------------\n";
    std::cout << std::left
              << std::setw(7)  << "ID"
              << std::setw(18) << "Turnamen"
              << std::setw(12) << "Game"
              << std::setw(8)  << "Slot"
              << std::setw(23) << "Jadwal Main"
              << std::setw(20) << "Venue"
              << std::setw(26) << "Rules" << "\n";
    std::cout << "--------------------------------------------------------------------------------------------------------------------\n";

    bool ada = false;
    for (const std::string& line : lines) {
        std::vector<std::string> c = splitCsv(line);
        if (c.size() < 5 || c[0] == "ID_Turnamen" || c[0] == "ID") continue;
        bool baru = (c.size() >= 15);
        std::string status = baru ? c[14] : c[4];
        if (status != "Open" && status != "OPEN") continue;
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
        std::string rules = "-";
        if (baru && c.size() >= 19 && !c[18].empty()) rules = c[18];
        else if (!baru && c.size() >= 6 && !c[5].empty()) rules = c[5];

        std::cout << std::left
                  << std::setw(7)  << c[0]
                  << std::setw(18) << c[1].substr(0, 16)
                  << std::setw(12) << c[2].substr(0, 10)
                  << std::setw(8)  << (std::to_string(jml) + "/" + c[3])
                  << std::setw(23) << tgl.substr(0, 21)
                  << std::setw(20) << venue.substr(0, 18)
                  << std::setw(26) << rules.substr(0, 24) << "\n";
    }
    if (!ada) std::cout << "Belum ada turnamen Open.\n";
    std::cout << "--------------------------------------------------------------------------------------------------------------------\n";
}
void Participant::registerTournament() {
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

    std::string rules = "-";
    if (baru && sel.size() >= 19 && !sel[18].empty()) rules = sel[18];
    else if (!baru && sel.size() >= 6 && !sel[5].empty()) rules = sel[5];

    std::string jadwal = baru ? sel[7] : "-";
    if (baru && sel.size() >= 9 && !sel[8].empty() && sel[8] != "-" && sel[8] != sel[7]) {
        jadwal += " s/d " + sel[8];
    }

    std::cout << "\n--- DETAIL & RULES TURNAMEN ---\n";
    std::cout << "Turnamen : " << sel[1] << " (" << sel[2] << ")\n";
    std::cout << "Rules    : " << rules << "\n";
    std::cout << "Jadwal   : " << jadwal << "\n";
    std::cout << "Venue    : " << (baru ? sel[4] : "-") << "\n";

    std::string teamName;
    std::cout << "Masukkan Nama Tim (0 untuk batal): ";
    std::getline(std::cin, teamName);
    if (teamName == "0" || teamName.empty()) return;

    FileManager::appendToFile("data/participants.csv", sel[0] + "," + sel[1] + "," + teamName + "," + username);
    std::string accPath = "data/accounts/" + username + ".csv";
    if (!FileManager::readFile(accPath).empty()) {
        FileManager::appendToFile(accPath, "," + sel[1] + "," + sel[2] + "," + jadwal + "," + teamName + ",-,0," + (baru ? sel[4] : "-"));
    }

    if (maxSlots > 0 && (count + 1) >= maxSlots) {
        std::vector<Tournament> legacy = Tournament::loadTournaments();
        for (Tournament& t : legacy) {
            if (t.getId() == sel[0]) { t.setStatus("Full"); break; }
        }
        if (!legacy.empty()) Tournament::updateAllTournaments(legacy);
    }
    std::cout << "[SUKSES] Tim \"" << teamName << "\" berhasil didaftarkan!\n";
}
void Participant::viewJoinedTournaments() {
    std::vector<std::string> pLines = FileManager::readFile("data/participants.csv");
    std::vector<std::string> tLines = FileManager::readFile("data/tournament.csv");

    std::cout << "\n----------------------------------------------------------------------------------------------------\n";
    std::cout << std::left
              << std::setw(7)  << "ID"
              << std::setw(20) << "Turnamen"
              << std::setw(16) << "Tim"
              << std::setw(22) << "Tgl Main"
              << std::setw(13) << "Game"
              << std::setw(20) << "Venue" << "\n";
    std::cout << "----------------------------------------------------------------------------------------------------\n";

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
            std::cout << std::left
                      << std::setw(7)  << pc[0]
                      << std::setw(20) << pc[1].substr(0, 18)
                      << std::setw(16) << pc[2].substr(0, 14)
                      << std::setw(22) << tgl.substr(0, 20)
                      << std::setw(13) << game.substr(0, 11)
                      << std::setw(20) << venue.substr(0, 18) << "\n";
        }
    }
    if (!ada) std::cout << "Kamu belum mendaftarkan tim ke turnamen mana pun.\n";
    std::cout << "----------------------------------------------------------------------------------------------------\n";
}

void Participant::menuProfile() {
    int choice = 0;
    while (choice != 4) {
        std::cout << "\n--- PROFILE (" << username << ") ---\n";
        std::cout << "1. Lihat Riwayat Turnamen\n";
        std::cout << "2. Ubah Password\n";
        std::cout << "3. Hapus Akun\n";
        std::cout << "4. Kembali\n";
        choice = readChoice("Pilih (1-4): ");

        if (choice == 1) viewTournamentHistory();
        else if (choice == 2) changePassword();
        else if (choice == 3) {
            deleteAccount();
            if (username.empty()) return;
        }
        else if (choice != 4) std::cout << "[ERROR] Pilihan salah!\n";
    }
}

void Participant::viewTournamentHistory() {
    std::vector<std::string> lines = FileManager::readFile("data/accounts/" + username + ".csv");

    std::cout << "\n----------------------------------------------------------------------------------------------------\n";
    std::cout << std::left
              << std::setw(20) << "Turnamen"
              << std::setw(12) << "Game"
              << std::setw(15) << "Tgl_Tur"
              << std::setw(10) << "Tim"
              << std::setw(5)  << "#"
              << std::setw(12) << "Prize"
              << std::setw(22) << "Venue" << "\n";
    std::cout << "----------------------------------------------------------------------------------------------------\n";

    bool ada = false;
    for (size_t i = 1; i < lines.size(); ++i) {
        std::vector<std::string> c = splitCsv(lines[i]);
        if (c.size() >= 8 && !c[1].empty() && c[1] != "-") {
            ada = true;
            std::cout << std::left
                      << std::setw(20) << c[1].substr(0, 18)
                      << std::setw(12) << c[2].substr(0, 10)
                      << std::setw(15) << c[3].substr(0, 13)
                      << std::setw(10) << c[4].substr(0, 8)
                      << std::setw(5)  << c[5]
                      << std::setw(12) << c[6].substr(0, 10)
                      << std::setw(22) << c[7].substr(0, 20) << "\n";
        }
    }
    if (!ada) std::cout << "Belum ada riwayat turnamen.\n";
    std::cout << "----------------------------------------------------------------------------------------------------\n";
}

void Participant::changePassword() {
    std::string accPath = "data/accounts/" + username + ".csv";
    std::vector<std::string> lines = FileManager::readFile(accPath);
    if (lines.size() < 2) { std::cout << "[ERROR] File akun tidak ditemukan!\n"; return; }

    std::string oldPass, newPass, confirmPass;
    std::cout << "\nMasukkan Password Lama : "; std::cin >> oldPass;
    std::vector<std::string> row2 = splitCsv(lines[1]);
    if (row2.empty() || row2[0] != oldPass) {
        std::cin.ignore(10000, '\n');
        std::cout << "[GAGAL] Password lama salah!\n";
        return;
    }

    std::cout << "Masukkan Password Baru : "; std::cin >> newPass;
    std::cout << "Konfirmasi Password    : "; std::cin >> confirmPass;
    std::cin.ignore(10000, '\n');
    if (newPass != confirmPass || newPass.empty()) {
        std::cout << "[GAGAL] Konfirmasi password tidak cocok!\n";
        return;
    }

    row2[0] = newPass;
    std::string rebuilt;
    for (size_t i = 0; i < row2.size(); ++i) {
        rebuilt += row2[i] + (i + 1 < row2.size() ? "," : "");
    }
    lines[1] = rebuilt;
    FileManager::writeAll(accPath, lines);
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
    std::cin >> confirmPass;

    std::vector<std::string> row2 = splitCsv(lines[1]);
    if (row2.empty() || row2[0] != confirmPass) {
        std::cin.ignore(10000, '\n');
        std::cout << "[GAGAL] Password salah! Penghapusan akun dibatalkan.\n";
        return;
    }

    std::cout << "Yakin ingin menghapus akun \"" << username << "\" secara permanen? (y/n): ";
    std::cin >> confirmChoice;
    std::cin.ignore(10000, '\n');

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
