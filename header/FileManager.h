#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <vector>

class FileManager {
public:
    // Fungsi umum buat baca isi file CSV baris per baris
    static std::vector<std::string> readFile(const std::string& filename);
    
    // Fungsi buat nambahin data baru (append ke baris paling bawah)
    static void appendToFile(const std::string& filename, const std::string& data);
    
    // Fungsi buat nulis ulang seluruh isi file (biasanya dipake pas update/delete data)
    static void writeAll(const std::string& filename, const std::vector<std::string>& lines);
};

#endif