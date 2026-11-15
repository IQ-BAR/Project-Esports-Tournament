#ifndef ORGANIZER_H
#define ORGANIZER_H

#include "User.h"

class Organizer : public User {
public:
    Organizer(int id, std::string uname, std::string pass) 
        : User(id, uname, pass, "organizer") {}

    // Override fungsi showMenu khusus Penyelenggara
    void showMenu() override;
    
    // Fitur khusus Organizer
    void createTournament();
    void viewTournaments();
    void viewParticipants();
    void updateTournamentStatus();
    void deleteTournament();
};

#endif