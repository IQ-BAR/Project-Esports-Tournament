#include "header/Organizer.h"
#include "header/Tournament.h"
#include "header/FileManager.h"
#include <iostream>
#include <sstream>
#include <vector>

void Organizer::showMenu() {
    int choice;
    do {
        std::cout << "\n========================================\n";
        std::cout << "      MENU PENYELENGGARA (ORGANIZER)    \n";
        std::cout << "========================================\n";
        std::cout << "1. Buat Turnamen Baru\n";
        std::cout << "2. Lihat Daftar Turnamen\n";
        std::cout << "3. Lihat Tim Peserta\n";
        std::cout << "4. Update Status Turnamen\n";
        std::cout << "5. Hapus Turnamen / Slot Tim\n";
        std::cout << "6. Logout\n";
        
        // Validasi input menu utama Organizer (mencegah infinite loop kalau inputnya huruf)
        while (true) {
            std::cout << "Pilih opsi (angka): ";
            std::cin >> choice;

            if (std::cin.fail()) {
                std::cin.clear(); // Bersihin status error
                std::cin.ignore(10000, '\n'); // Buang sampah input
                std::cout << "[ERROR] Masukkan angka yang benar!\n";
            } else {
                std::cin.ignore(10000, '\n'); // Bersihin sisa enter
                break; // Keluar dari while(true) khusus input, lanjut ke switch-case
            }
        }

        switch(choice) {
            case 1: createTournament(); break;
            case 2: viewTournaments(); break;
            case 3: viewParticipants(); break;
            case 4: updateTournamentStatus(); break;
            case 5: deleteTournament(); break;
            case 6: std::cout << "Logging out dari akun penyelenggara...\n"; break;
            default: std::cout << "Opsi tidak valid! Pilih angka 1 sampai 6.\n";
        }
    } while(choice != 6);
}

// 1. Membuat turnamen baru dan menyimpannya ke tournament.csv
void Organizer::createTournament() {
    std::string id, name, game;
    int maxSlots;

    std::cout << "\n--- BUAT TURNAMEN BARU ---\n";
    std::cout << "Masukkan ID Turnamen (cth: PGL1, 01): ";
    std::cin >> id;
    std::cin.ignore();

    std::cout << "Masukkan Nama Turnamen: ";
    std::getline(std::cin, name);

    std::cout << "Masukkan Divisi Game (cth: MLBB, PUBG Mobile, CS2): ";
    std::getline(std::cin, game);

    // Validasi khusus untuk input angka (Max Slots) supaya ga looping kalau user ngetik huruf
    while (true) {
        std::cout << "Masukkan Maksimal Slot Tim (angka): ";
        std::cin >> maxSlots;

        if (std::cin.fail()) {
            std::cin.clear(); // Reset status error cin
            std::cin.ignore(10000, '\n'); // Buang input yang salah
            std::cout << "[ERROR] Input harus berupa angka! Coba lagi.\n";
        } else {
            std::cin.ignore();
            break; // Input valid, keluar dari loop validasi
        }
    }

    // Status awal Open
    Tournament newTourney(id, name, game, maxSlots, "Open");
    Tournament::saveTournament(newTourney);

    std::cout << "Sukses! Turnamen \"" << name << "\" berhasil dibuat.\n";
}

// 2. Melihat seluruh daftar turnamen yang ada
void Organizer::viewTournaments() {
    std::vector<Tournament> list = Tournament::loadTournaments();

    std::cout << "\n--- DAFTAR SELURUH TURNAMEN ---\n";
    if (list.empty()) {
        std::cout << "Belum ada turnamen yang terdaftar di sistem.\n";
        return;
    }

    for (const Tournament& t : list) {
        std::cout << "ID: " << t.getId() 
                  << " | Nama: " << t.getName() 
                  << " | Game: " << t.getGame() 
                  << " | Max Slot: " << t.getMaxSlots() 
                  << " | Status: " << t.getStatus() << "\n";
    }
}

// 3. Melihat tim peserta berdasarkan filter ID Turnamen yang dipilih admin
void Organizer::viewParticipants() {
    // Tampilkan dulu daftar turnamen biar admin tau ID-nya
    std::vector<Tournament> tourneyList = Tournament::loadTournaments();
    
    std::cout << "\n--- PILIH TURNAMEN UNTUK LIHAT PESERTA ---\n";
    if (tourneyList.empty()) {
        std::cout << "Belum ada turnamen yang terdaftar di sistem.\n";
        return;
    }

    std::vector<std::string> participantLines = FileManager::readFile("data/participants.csv");

    for (const Tournament& t : tourneyList) {
        // Hitung jumlah tim terdaftar biar admin dapet info slot juga
        int currentCount = 0;
        for (const std::string& line : participantLines) {
            std::stringstream ss(line);
            std::string pTourId;
            if (std::getline(ss, pTourId, ',')) {
                if (pTourId == t.getId()) {
                    currentCount++;
                }
            }
        }

        std::cout << "ID: " << t.getId() 
                  << " | Nama: " << t.getName() 
                  << " | Game: " << t.getGame() 
                  << " | Slot: " << currentCount << "/" << t.getMaxSlots() 
                  << " | Status: " << t.getStatus() << "\n";
    }

    // Minta admin input ID turnamen yang mau dilihat detail pesertanya
    std::string targetId;
    std::cout << "\nMasukkan ID Turnamen yang ingin dilihat pesertanya: ";
    std::cin >> targetId;
    std::cin.ignore();

    std::cout << "\n--- DAFTAR TIM PESERTA UNTUK TURNAMEN (ID: " << targetId << ") ---\n";
    bool found = false;
    int nomor = 1;

    for (const std::string& line : participantLines) {
        std::stringstream ss(line);
        std::string tId, tName, teamName, leader;

        if (std::getline(ss, tId, ',') &&
            std::getline(ss, tName, ',') &&
            std::getline(ss, teamName, ',') &&
            std::getline(ss, leader, ',')) {
            
            // Filter berdasarkan ID turnamen yang dipilih admin
            if (tId == targetId) {
                found = true;
                std::cout << nomor++ << ". Nama Tim: " << teamName 
                          << " | Leader: " << leader 
                          << " | Turnamen: " << tName << "\n";
            }
        }
    }

    if (!found) {
        std::cout << "Belum ada tim yang mendaftar di turnamen dengan ID tersebut, atau ID tidak valid.\n";
    }
}

// 4. Mengubah status turnamen (Open -> Closed / Full / dll)
void Organizer::updateTournamentStatus() {
    viewTournaments();

    std::string targetId;
    std::cout << "\nMasukkan ID Turnamen yang statusnya mau di-update: ";
    std::cin >> targetId;
    std::cin.ignore();

    std::vector<Tournament> list = Tournament::loadTournaments();
    bool found = false;

    for (Tournament& t : list) {
        if (t.getId() == targetId) {
            found = true;
            std::string newStatus;
            std::cout << "Status saat ini: " << t.getStatus() << "\n";
            std::cout << "Masukkan status baru (Open / Closed / Full): ";
            std::getline(std::cin, newStatus);

            t.setStatus(newStatus);
            break;
        }
    }

    if (found) {
        Tournament::updateAllTournaments(list);
        std::cout << "Status turnamen berhasil diperbarui!\n";
    } else {
        std::cout << "Turnamen dengan ID tersebut tidak ditemukan.\n";
    }
}

// 5. Menghapus turnamen atau membersihkan data tim peserta
void Organizer::deleteTournament() {
    int subChoice;
    std::cout << "\n--- MENU HAPUS DATA ---\n";
    std::cout << "1. Hapus Turnamen\n";
    std::cout << "2. Hapus/Keluarkan Tim dari Turnamen\n";
    
    // Validasi input sub-menu hapus
    while (true) {
        std::cout << "Pilih opsi (angka): ";
        std::cin >> subChoice;

        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "[ERROR] Masukkan angka yang benar!\n";
        } else {
            std::cin.ignore();
            break;
        }
    }

    if (subChoice == 1) {
        viewTournaments();
        std::string targetId;
        std::cout << "\nMasukkan ID Turnamen yang ingin DIHAPUS PERMANEN: ";
        std::cin >> targetId;
        std::cin.ignore();

        std::vector<Tournament> list = Tournament::loadTournaments();
        std::vector<Tournament> updatedList;
        bool deleted = false;

        for (const Tournament& t : list) {
            if (t.getId() != targetId) {
                updatedList.push_back(t);
            } else {
                deleted = true;
            }
        }

        if (deleted) {
            Tournament::updateAllTournaments(updatedList);
            std::cout << "Turnamen ID " << targetId << " berhasil dihapus dari sistem.\n";
        } else {
            std::cout << "ID Turnamen tidak ditemukan.\n";
        }

    } else if (subChoice == 2) {
        viewParticipants();
        std::string targetId;
        std::string targetTeam;
        std::string targetLeader; 

        std::cout << "\nMasukkan ID Turnamen tempat tim terdaftar: ";
        std::cin >> targetId;
        std::cin.ignore();
        
        std::cout << "Masukkan Nama Tim yang ingin dikeluarkan: ";
        std::getline(std::cin, targetTeam);

        std::cout << "Masukkan Username Leader Tim tersebut (untuk konfirmasi): ";
        std::getline(std::cin, targetLeader);

        std::vector<std::string> lines = FileManager::readFile("data/participants.csv");
        std::vector<std::string> updatedLines;
        bool removed = false;

        for (const std::string& line : lines) {
            std::stringstream ss(line);
            std::string tId, tName, teamName, leader;

            if (std::getline(ss, tId, ',') &&
                std::getline(ss, tName, ',') &&
                std::getline(ss, teamName, ',') &&
                std::getline(ss, leader, ',')) {
                
                // Syarat hapus: ID Turnamen, Nama Tim, DAN Leader harus cocok semua!
                if (tId == targetId && teamName == targetTeam && leader == targetLeader) {
                    removed = true;
                    continue; // Skip baris ini (artinya dihapus)
                }
            }
            updatedLines.push_back(line);
        }

        if (removed) {
            FileManager::writeAll("data/participants.csv", updatedLines);
            std::cout << "Sukses! Tim \"" << targetTeam << "\" dengan leader " << targetLeader << " berhasil dikeluarkan dari turnamen.\n";
        } else {
            std::cout << "Data tidak ditemukan atau kombinasi ID, Nama Tim, dan Leader tidak cocok!\n";
        }
    } else {
        std::cout << "Pilihan tidak valid.\n";
    }
}