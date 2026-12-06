#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include "header/FileManager.h"
#include "header/User.h"
#include "header/Organizer.h"
#include "header/Participant.h"

// Fungsi pembantu untuk mengecek apakah file akun sudah ada
bool isAccountFileExists(const std::string& filename) {
    std::ifstream file(filename);
    return file.good();
}

int main() {
    std::system("");

    int menuUtama = 0;
    while (menuUtama != 3) {
        std::cout << "\n========================================\n";
        std::cout << "     ESPORTS TOURNAMENT MANAGEMENT SYSTEM \n";
        std::cout << "========================================\n";
        std::cout << "1. Login Akun\n";
        std::cout << "2. Registrasi Akun Baru\n";
        std::cout << "3. Keluar Program\n";

        while (true) {
            std::cout << "Pilih opsi (angka): ";
            std::cin >> menuUtama;

            if (std::cin.fail()) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout << "[ERROR] Masukkan angka yang benar!\n";
            } else {
                std::cin.ignore(10000, '\n');
                break;
            }
        }

        if (menuUtama == 1) {
            // === 1. HALAMAN LOGIN (Baca data/accounts/<username>.csv) ===
            std::string inputUser, inputPass;
            std::cout << "\n--- HALAMAN LOGIN ---\n";
            std::cout << "User     : ";
            std::cin >> inputUser;
            std::cout << "Password : ";
            std::cin >> inputPass;
            std::cin.ignore(10000, '\n');

            std::string userFilePath = "data/accounts/" + inputUser + ".csv";
            User* currentUser = nullptr;
            bool isLoggedIn = false;

            if (isAccountFileExists(userFilePath)) {
                std::vector<std::string> lines = FileManager::readFile(userFilePath);
                if (lines.size() >= 3) {
                    std::stringstream ssPass(lines[1]);
                    std::string filePass;
                    std::getline(ssPass, filePass, ',');

                    std::stringstream ssRole(lines[2]);
                    std::string fileRole;
                    std::getline(ssRole, fileRole, ',');

                    if (filePass == inputPass) {
                        isLoggedIn = true;
                        if (fileRole == "admin" || fileRole == "Admin" || fileRole == "organizer" || fileRole == "Organizer") {
                            currentUser = new Organizer(1, inputUser, filePass);
                        } else if (fileRole == "participant" || fileRole == "Participant") {
                            currentUser = new Participant(1, inputUser, filePass);
                        }
                    }
                }
            }

            if (isLoggedIn && currentUser != nullptr) {
                std::cout << "\n[SUKSES] Login berhasil! Welcome back, " << currentUser->getUsername() << "!\n";
                currentUser->showMenu();
                delete currentUser;
                currentUser = nullptr;
            } else {
                std::cout << "\n[GAGAL] Username tidak ditemukan atau password salah!\n";
            }

        } else if (menuUtama == 2) {
            // === 2. HALAMAN REGISTRASI (Otomatis buat data/accounts/<username>.csv) ===
            std::cout << "\n--- HALAMAN REGISTRASI AKUN BARU ---\n";

            while (true) {
                int roleChoice;
                std::string selectedRole;

                // Langkah 1: Input Opsi (1) Participant, (2) Admin
                std::cout << "Input Opsi:\n";
                std::cout << "(1) Participant\n";
                std::cout << "(2) Admin\n";
                while (true) {
                    std::cout << "Pilih opsi (1/2): ";
                    std::cin >> roleChoice;
                    if (std::cin.fail()) {
                        std::cin.clear();
                        std::cin.ignore(10000, '\n');
                        std::cout << "[ERROR] Masukkan angka 1 atau 2!\n";
                    } else {
                        std::cin.ignore(10000, '\n');
                        if (roleChoice == 1) {
                            selectedRole = "participant";
                            break;
                        } else if (roleChoice == 2) {
                            selectedRole = "admin";
                            break;
                        } else {
                            std::cout << "[ERROR] Pilihan tidak valid. Masukkan 1 atau 2!\n";
                        }
                    }
                }

                // Langkah 2: Input Username & Cek apakah file akun sudah ada
                std::string regUser;
                std::cout << "Input Username : ";
                std::cin >> regUser;
                std::cin.ignore(10000, '\n');

                std::string userFilePath = "data/accounts/" + regUser + ".csv";
                if (isAccountFileExists(userFilePath)) {
                    std::vector<std::string> existingLines = FileManager::readFile(userFilePath);
                    std::string existingRole = "";
                    if (existingLines.size() >= 3) {
                        std::stringstream ssRole(existingLines[2]);
                        std::getline(ssRole, existingRole, ',');
                    }
                    std::cout << "\n[INFO] Username \"" << regUser << "\" sudah terdaftar sebagai " << existingRole << "! Kembali ke Langkah 1...\n\n";
                    continue;
                }

                // Langkah 3: Input Password -> Simpan ke file baru data/accounts/<username>.csv
                std::string regPass;
                std::cout << "Input Password : ";
                std::cin >> regPass;
                std::cin.ignore(10000, '\n');

                std::vector<std::string> newFileLines;
                if (selectedRole == "admin") {
                    newFileLines.push_back("Password,ID_Turnamen,Name_Turnamen,Game,Slot,Venue,Tgl_OpenReg,Tgl_CloseReg,Tgl_MainW,Tgl_Selesai,Panitia,Anggaran,Sponsor,Fee,Prizepool,Status,Juara_1,Juara_2,Juara_3");
                    newFileLines.push_back(regPass + ",-,-,-,-,-,-,-,-,-," + regUser + ",-,-,-,-,-,-,-,-");
                    newFileLines.push_back("admin,-,-,-,-,-,-,-,-,-,-,-,-,-,-,-,-,-,-");
                } else {
                    newFileLines.push_back("Password,Turnamen,Game,Tgl_Tur,Tim,#,Prize,Venue");
                    newFileLines.push_back(regPass + ",-,-,-,-,-,-,-");
                    newFileLines.push_back("participant,-,-,-,-,-,-,-");
                }

                FileManager::writeAll(userFilePath, newFileLines);

                std::cout << "\n[SUKSES] File akun baru \"" << userFilePath << "\" berhasil dibuat!\n";
                std::cout << "Silakan login menggunakan akun baru tersebut.\n";
                break;
            }

        } else if (menuUtama == 3) {
            std::cout << "\nProgram selesai.\n";
        } else {
            std::cout << "\n[ERROR] Opsi tidak valid! Pilih 1, 2, atau 3.\n";
        }
    }

    return 0;
}
