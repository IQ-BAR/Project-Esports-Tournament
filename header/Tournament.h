#ifndef TOURNAMENT_H
#define TOURNAMENT_H

#include <string>
#include <vector>

class Tournament {
private:
    std::string tournamentId;
    std::string name;
    std::string game;
    int maxSlots;
    std::string status; // Contoh: Open, Closed, Full

public:
    // Constructor
    Tournament(std::string id, std::string tName, std::string tGame, int slots, std::string tStatus);

    // Encapsulation (Getters & Setters)
    std::string getId() const;
    std::string getName() const;
    std::string getGame() const;
    int getMaxSlots() const;
    std::string getStatus() const;
    
    void setStatus(const std::string& newStatus);

    // Fungsi Statis untuk Operasional File (CSV Handling khusus Turnamen)
    static std::vector<Tournament> loadTournaments();
    static void saveTournament(const Tournament& t);
    static void updateAllTournaments(const std::vector<Tournament>& tournaments);
};

#endif