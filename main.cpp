#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include "header/FileManager.h"
#include "header/User.h"
#include "header/Organizer.h"
#include "header/Participant.h"

int main() {
    // Biar konsol aman dari karakter aneh
    std::system(""); 

    int menuUtama = 0;
    while (menuUtama != 3) {
        std::cout << "\n========================================\n";
        std::cout << "     ESPORTS TOURNAMENT MANAGEMENT SYSTEM \n";
        std::cout << "========================================\n";
        std::cout << "1. Login Akun\n";
        std::cout << "2. Registrasi Akun Baru\n";
        std::cout << "3. Keluar Program\n";
        
        // Validasi input menu utama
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
            // === 1. HALAMAN LOGIN ===
            std::string inputUser, inputPass;
            std::cout << "\n--- HALAMAN LOGIN ---\n";
            std::cout << "Masukkan Username : ";
            std::cin >> inputUser;
            std::cout << "Masukkan Password : ";
            std::cin >> inputPass;
            std::cin.ignore();

            // Baca database users.csv
            std::vector<std::string> userLines = FileManager::readFile("data/users.csv");
            User* currentUser = nullptr; 
            bool isLoggedIn = false;

            for (const std::string& line : userLines) {
                std::stringstream ss(line);
                std::string sId, uname, pass, role;

                // Parsing format CSV: ID,Username,Password,Role
                if (std::getline(ss, sId, ',') &&
                    std::getline(ss, uname, ',') &&
                    std::getline(ss, pass, ',') &&
                    std::getline(ss, role, ',')) {
                    
                    if (uname == inputUser && pass == inputPass) {
                        isLoggedIn = true;
                        int id = std::stoi(sId);

                        // Polimorfisme: Alokasi objek turunan berdasarkan role
                        if (role == "organizer" || role == "Organizer") {
                            currentUser = new Organizer(id, uname, pass);
                        } else if (role == "participant" || role == "Participant") {
                            currentUser = new Participant(id, uname, pass);
                        }
                        break;
                    }
                }
            }

            if (isLoggedIn && currentUser != nullptr) {
                std::cout << "\n[SUKSES] Login berhasil! Welcome back, " << currentUser->getUsername() << "!\n";
                
                // Memanggil fungsi showMenu secara polimorfik
                currentUser->showMenu();

                // Bersihin memori pointer biar ga kena memory leak
                delete currentUser;
                currentUser = nullptr;
            } else {
                std::cout << "\n[GAGAL] Username atau password salah!\n";
            }

        } else if (menuUtama == 2) {
            // === 2. HALAMAN REGISTRASI ===
            std::string regUser, regPass;
            int roleChoice;
            std::string selectedRole;

            std::cout << "\n--- HALAMAN REGISTRASI AKUN BARU ---\n";
            std::cout << "Masukkan Username baru: ";
            std::cin >> regUser;
            std::cin.ignore();

            // Cek apakah username sudah terdaftar
            std::vector<std::string> userLines = FileManager::readFile("data/users.csv");
            bool isRegistered = false;
            std::string existingRole = "";

            for (const std::string& line : userLines) {
                std::stringstream ss(line);
                std::string sId, uname, pass, role;
                if (std::getline(ss, sId, ',') &&
                    std::getline(ss, uname, ',') &&
                    std::getline(ss, pass, ',') &&
                    std::getline(ss, role, ',')) {
                    
                    if (uname == regUser) {
                        isRegistered = true;
                        existingRole = role;
                        break;
                    }
                }
            }

            if (isRegistered) {
                std::cout << "\n[INFO] Akun \"" << regUser << "\" telah terdaftar sebagai " << existingRole << "!\n";
                std::cout << "Silakan gunakan akun lain atau kembali ke menu login.\n";
            } else {
                // Belum terdaftar, pilih tipe akun
                std::cout << "Pilih Tipe Akun:\n";
                std::cout << "1. Organizer\n";
                std::cout << "2. Participant\n";
                
                while (true) {
                    std::cout << "Pilih tipe (angka 1/2): ";
                    std::cin >> roleChoice;

                    if (std::cin.fail()) {
                        std::cin.clear();
                        std::cin.ignore(10000, '\n');
                        std::cout << "[ERROR] Masukkan angka 1 atau 2!\n";
                    } else {
                        std::cin.ignore(10000, '\n');
                        if (roleChoice == 1) {
                            selectedRole = "Organizer";
                            break;
                        } else if (roleChoice == 2) {
                            selectedRole = "Participant";
                            break;
                        } else {
                            std::cout << "[ERROR] Pilihan tidak valid. Masukkan 1 atau 2!\n";
                        }
                    }
                }

                // Masukkan password
                std::cout << "Masukkan Password: ";
                std::cin >> regPass;
                std::cin.ignore();

                // Tentukan ID baru (misal: jumlah baris total + 1)
                int newId = userLines.size() + 1;

                // Format simpan ke CSV: ID,Username,Password,Role
                std::string newRecord = std::to_string(newId) + "," + regUser + "," + regPass + "," + selectedRole;
                FileManager::appendToFile("data/users.csv", newRecord);

                std::cout << "\n[SUKSES] Akun \"" << regUser << "\" berhasil terdaftar sebagai " << selectedRole << "!\n";
                std::cout << "Silakan login menggunakan akun baru tersebut.\n";
            }

        } else if (menuUtama == 3) {
            std::cout << "\nProgram selesai.\n";
        } else {
            std::cout << "\n[ERROR] Opsi tidak valid! Pilih 1, 2, atau 3.\n";
        }
    }

    return 0;
}