#include "header/Participant.h"
#include "header/Tournament.h"
#include "header/FileManager.h"
#include <iostream>
#include <sstream>
#include <vector>

void Participant::showMenu() {
    int choice;
    do {
        std::cout << "\n========================================\n";
        std::cout << "         MENU PESERTA (PARTICIPANT)     \n";
        std::cout << "========================================\n";
        std::cout << "1. Lihat Daftar Turnamen Aktif\n";
        std::cout << "2. Daftar ke Turnamen\n";
        std::cout << "3. Cek Status Tim / Riwayat Saya\n";
        std::cout << "4. Logout\n";

        // Validasi input menu Participant (mencegah infinite loop jika input huruf)
        while (true) {
            std::cout << "Pilih opsi (angka): ";
            std::cin >> choice;

            if (std::cin.fail()) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout << "[ERROR] Input harus berupa angka! Coba lagi.\n";
            } else {
                std::cin.ignore(10000, '\n');
                break;
            }
        }

        switch(choice) {
            case 1: viewActiveTournaments(); break;
            case 2: registerTournament(); break;
            case 3: viewMyTeamStatus(); break;
            case 4: std::cout << "Logging out dari akun peserta...\n"; break;
            default: std::cout << "Opsi tidak valid! Pilih angka 1 sampai 4.\n";
        }
    } while(choice != 4);
}

// 1. Lihat Turnamen (Semua status dengan informasi slot)
void Participant::viewActiveTournaments() {
    std::vector<Tournament> list = Tournament::loadTournaments();
    std::vector<std::string> participantLines = FileManager::readFile("data/participants.csv");
    
    std::cout << "\n--- DAFTAR SELURUH TURNAMEN ---\n";
    if (list.empty()) {
        std::cout << "Belum ada turnamen yang terdaftar di sistem saat ini.\n";
        return;
    }

    for (const Tournament& t : list) {
        // Hitung berapa tim yang sudah terdaftar untuk Tournament ID ini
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
}

// 2. Daftar Turnamen dengan validasi slot & status
void Participant::registerTournament() {
    viewActiveTournaments();
    
    std::string targetId;
    std::cout << "\nMasukkan ID Turnamen yang ingin didaftar: ";
    std::cin >> targetId;
    std::cin.ignore();

    // Cek apakah turnamen valid dan statusnya Open
    std::vector<Tournament> tournaments = Tournament::loadTournaments();
    Tournament* selectedTourney = nullptr;
    
    for (Tournament& t : tournaments) {
        if (t.getId() == targetId) {
            selectedTourney = &t;
            break;
        }
    }

    if (!selectedTourney) {
        std::cout << "Turnamen dengan ID tersebut tidak ditemukan!\n";
        return;
    }

    if (selectedTourney->getStatus() != "Open" && selectedTourney->getStatus() != "OPEN") {
        std::cout << "Gagal! Pendaftaran untuk turnamen ini sudah ditutup.\n";
        return;
    }

    // Hitung jumlah peserta yang sudah terdaftar di turnamen ini
    std::vector<std::string> participantLines = FileManager::readFile("data/participants.csv");
    int currentRegisteredCount = 0;
    
    for (const std::string& line : participantLines) {
        std::stringstream ss(line);
        std::string sId;
        if (std::getline(ss, sId, ',')) {
            if (sId == targetId) {
                currentRegisteredCount++;
            }
        }
    }

    if (currentRegisteredCount >= selectedTourney->getMaxSlots()) {
        std::cout << "Slot turnamen ini sudah Penuh! Coba turnamen lain.\n";
        return;
    }

    // Input nama tim
    std::string teamName;
    std::cout << "Masukkan Nama Tim eSports kamu: ";
    std::getline(std::cin, teamName);

    // Format CSV: TournamentID,NamaTour,NamaTim,NamaLeader
    std::string record = selectedTourney->getId() + "," +
                         selectedTourney->getName() + "," +
                         teamName + "," +
                         username; // Username akun yang lagi login otomatis jadi Leader

    FileManager::appendToFile("data/participants.csv", record);
    
    // --- FITUR OTOMATIS: CEK APAKAH SLOT JADI PENUH SETELAH PENDAFTARAN INI ---
    participantLines = FileManager::readFile("data/participants.csv");
    int updatedCount = 0;
    for (const std::string& line : participantLines) {
        std::stringstream ss(line);
        std::string sId;
        if (std::getline(ss, sId, ',')) {
            if (sId == selectedTourney->getId()) {
                updatedCount++;
            }
        }
    }

    // Jika jumlah peserta sudah pas atau melebihi max slot, ubah status jadi Full
    if (updatedCount >= selectedTourney->getMaxSlots()) {
        std::vector<Tournament> allTournaments = Tournament::loadTournaments();
        for (Tournament& t : allTournaments) {
            if (t.getId() == selectedTourney->getId()) {
                t.setStatus("Full");
                break;
            }
        }
        Tournament::updateAllTournaments(allTournaments);
    }
    // -----------------------------------------------------------------------

    std::cout << "Tim \"" << teamName << "\" berhasil terdaftar di turnamen " << selectedTourney->getName() << "!\n";
    if (updatedCount >= selectedTourney->getMaxSlots()) {
        std::cout << "[INFO] Slot turnamen telah terpenuhi. Status turnamen otomatis berubah menjadi FULL!\n";
    }
}

// 3. Cek status tim / riwayat turnamen yang pernah diikuti user
void Participant::viewMyTeamStatus() {
    std::vector<std::string> lines = FileManager::readFile("data/participants.csv");
    
    std::cout << "\n--- RIWAYAT TIM & TURNAMEN SAYA ---\n";
    bool found = false;
    
    for (const std::string& line : lines) {
        std::stringstream ss(line);
        std::string tId, tName, teamName, leader;

        if (std::getline(ss, tId, ',') &&
            std::getline(ss, tName, ',') &&
            std::getline(ss, teamName, ',') &&
            std::getline(ss, leader, ',')) {
            
            // Filter berdasarkan username leader yang lagi login
            if (leader == username) {
                found = true;
                std::cout << "- Turnamen: " << tName 
                          << " | Nama Tim: " << teamName 
                          << " | Status Leader: " << leader << " (Kamu)\n";
            }
        }
    }

    if (!found) {
        std::cout << "Kamu belum mendaftarkan tim ke turnamen manapun.\n";
    }
}