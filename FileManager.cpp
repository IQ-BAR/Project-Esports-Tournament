#include "header/FileManager.h"
#include <fstream>
#include <iostream>
#include <sstream>

std::vector<std::string> FileManager::readFile(const std::string& filename) {
    std::vector<std::string> lines;
    std::ifstream file(filename);
    
    if (!file.is_open()) {
        // Kalau file belum ada, kembalikan vector kosong (nanti bisa otomatis dibikin)
        return lines;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            lines.push_back(line);
        }
    }
    file.close();
    return lines;
}

bool FileManager::appendToFile(const std::string& filename, const std::string& data) {
    std::ofstream file(filename, std::ios::app); // Mode append
    if (file.is_open()) {
        file << data << "\n";
        file.close();
        if (!file.fail()) {
            return true;
        }
    } else {
        std::cerr << "Gagal membuka file untuk append: " << filename << std::endl;
    }
    return false;
}

bool FileManager::writeAll(const std::string& filename, const std::vector<std::string>& lines) {
    std::ofstream file(filename, std::ios::trunc); // Timpa isi file dengan yang baru
    if (file.is_open()) {
        for (const std::string& line : lines) {
            file << line << "\n";
        }
        file.close();
        if (!file.fail()) {
            return true;
        }
    } else {
        std::cerr << "Gagal menulis ulang file: " << filename << std::endl;
    }
    return false;
}