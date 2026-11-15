#ifndef PARTICIPANT_H
#define PARTICIPANT_H

#include "User.h"

class Participant : public User {
public:
    Participant(int id, std::string uname, std::string pass) 
        : User(id, uname, pass, "participant") {}

    // Override fungsi showMenu khusus Peserta
    void showMenu() override;

    // Fitur khusus Participant
    void viewActiveTournaments();
    void registerTournament();
    void viewMyTeamStatus();
};

#endif