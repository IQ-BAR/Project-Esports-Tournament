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
    std::string venue;
    std::string registrationOpen;
    std::string registrationClose;
    std::string mainDate;
    std::string finishDate;
    std::string organizer;
    long long targetBudget;
    long long sponsorAmount;
    long long registrationFee;
    long long prizePool;
    std::string status; // Contoh: Open, Closed, Full
    std::string firstPlace;
    std::string secondPlace;
    std::string thirdPlace;
    bool detailedFormat;

public:
    // Constructor
    Tournament();
    Tournament(std::string id, std::string tName, std::string tGame, int slots, std::string tStatus);
    Tournament(std::string id, std::string tName, std::string tGame, int slots,
               std::string tVenue, std::string tRegistrationOpen,
               std::string tRegistrationClose, std::string tMainDate,
               std::string tFinishDate, std::string tOrganizer,
               long long tTargetBudget, long long tSponsorAmount,
               long long tRegistrationFee, long long tPrizePool,
               std::string tStatus, std::string tFirstPlace,
               std::string tSecondPlace, std::string tThirdPlace);

    // Encapsulation (Getters & Setters)
    std::string getId() const;
    std::string getName() const;
    std::string getGame() const;
    int getMaxSlots() const;
    std::string getVenue() const;
    std::string getRegistrationOpen() const;
    std::string getRegistrationClose() const;
    std::string getMainDate() const;
    std::string getFinishDate() const;
    std::string getOrganizer() const;
    long long getTargetBudget() const;
    long long getSponsorAmount() const;
    long long getRegistrationFee() const;
    long long getPrizePool() const;
    std::string getStatus() const;
    std::string getFirstPlace() const;
    std::string getSecondPlace() const;
    std::string getThirdPlace() const;
    bool hasDetailedFormat() const;
    
    void setStatus(const std::string& newStatus);
    void setName(const std::string& newName);
    void setOrganizer(const std::string& newOrganizer);
    void setRegistrationDates(const std::string& openDate, const std::string& closeDate);
    void setMatchDates(const std::string& startDate, const std::string& endDate);
    void setSponsorAmount(long long amount);
    void setFinancials(long long fee, long long pool);
    void setWinners(const std::string& first, const std::string& second,
                    const std::string& third);
    std::string toCsvRow() const;
    std::string toAccountCsvRow() const;

    // Fungsi Statis untuk Operasional File (CSV Handling khusus Turnamen)
    static std::vector<Tournament> loadTournaments();
    static bool saveTournament(const Tournament& t);
    static bool updateAllTournaments(const std::vector<Tournament>& tournaments);
    static void refreshStatuses();
    static bool isValidDate(const std::string& value);
    static int compareDates(const std::string& first, const std::string& second);
};

#endif