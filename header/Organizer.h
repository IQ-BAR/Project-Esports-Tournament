#ifndef ORGANIZER_H
#define ORGANIZER_H

#include "User.h"
#include "Tournament.h"

class Organizer : public User {
public:
    Organizer(int id, std::string uname, std::string pass) 
        : User(id, uname, pass, "admin") {}

    // Override fungsi showMenu khusus Penyelenggara
    void showMenu() override;
    
    void createTournament();
    void viewTournaments();
    void viewAllTournaments();
    void viewMyTournaments();
    void viewTournamentSummary(const Tournament& tournament);
    void viewTournamentDetail(const std::string& tournamentId);
    void editTournament(const std::string& tournamentId);
    void removeTeam(const std::string& tournamentId);
    void completeTournament(const std::string& tournamentId);
    void deleteTournament(const std::string& tournamentId);
    void profile();
    void changeUsername();
    void changePassword();
    void deleteAccount();
};

#endif