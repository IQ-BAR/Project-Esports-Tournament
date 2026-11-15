#include "header/Tournament.h"
#include "header/FileManager.h"
#include <sstream>
#include <iostream>

// Constructor
Tournament::Tournament(std::string id, std::string tName, std::string tGame, int slots, std::string tStatus) 
    : tournamentId(id), name(tName), game(tGame), maxSlots(slots), status(tStatus) {}

// Getter ID sekarang return std::string
std::string Tournament::getId() const { return tournamentId; }
std::string Tournament::getName() const { return name; }
std::string Tournament::getGame() const { return game; }
int Tournament::getMaxSlots() const { return maxSlots; }
std::string Tournament::getStatus() const { return status; }

void Tournament::setStatus(const std::string& newStatus) {
    status = newStatus;
}

std::vector<Tournament> Tournament::loadTournaments() {
    std::vector<Tournament> list;
    std::vector<std::string> lines = FileManager::readFile("data/tournament.csv");

    for (const std::string& line : lines) {
        std::stringstream ss(line);
        std::string sId, name, game, sSlots, status;

        if (std::getline(ss, sId, ',') &&
            std::getline(ss, name, ',') &&
            std::getline(ss, game, ',') &&
            std::getline(ss, sSlots, ',') &&
            std::getline(ss, status, ',')) {
            
            // sId sudah string, jadi langsung masukkan tanpa std::stoi
            int slots = std::stoi(sSlots);
            list.emplace_back(sId, name, game, slots, status);
        }
    }
    return list;
}

void Tournament::saveTournament(const Tournament& t) {
    std::string data = t.getId() + "," + // t.getId() udah string
                       t.getName() + "," +
                       t.getGame() + "," +
                       std::to_string(t.getMaxSlots()) + "," +
                       t.getStatus();
                       
    FileManager::appendToFile("data/tournament.csv", data);
}

void Tournament::updateAllTournaments(const std::vector<Tournament>& tournaments) {
    std::vector<std::string> lines;
    for (const Tournament& t : tournaments) {
        std::string line = t.getId() + "," +
                           t.getName() + "," +
                           t.getGame() + "," +
                           std::to_string(t.getMaxSlots()) + "," +
                           t.getStatus();
        lines.push_back(line);
    }
    FileManager::writeAll("data/tournament.csv", lines);
}