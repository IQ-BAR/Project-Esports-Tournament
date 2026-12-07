#include "header/Tournament.h"
#include "header/FileManager.h"
#include <ctime>
#include <iostream>
#include <limits>
#include <sstream>

namespace {
std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> columns;
    std::stringstream stream(line);
    std::string column;
    while (std::getline(stream, column, ',')) {
        columns.push_back(column);
    }
    if (!line.empty() && line.back() == ',') {
        columns.push_back("");
    }
    return columns;
}

std::string joinCsv(const std::vector<std::string>& columns) {
    std::string line;
    for (size_t i = 0; i < columns.size(); ++i) {
        if (i > 0) line += ",";
        line += columns[i];
    }
    return line;
}

bool parseUnsigned(const std::string& value, long long& result) {
    if (value.empty()) return false;
    result = 0;
    for (char ch : value) {
        if (ch < '0' || ch > '9') return false;
        int digit = ch - '0';
        if (result > (std::numeric_limits<long long>::max() - digit) / 10) return false;
        result = result * 10 + digit;
    }
    return true;
}

bool parseMoney(const std::string& value, long long& result) {
    if (value == "-") {
        result = 0;
        return true;
    }
    std::string digits;
    for (char ch : value) {
        if (ch == '.') continue;
        if (ch < '0' || ch > '9') return false;
        digits += ch;
    }
    return parseUnsigned(digits, result);
}

std::string formatMoney(long long value) {
    std::string digits = std::to_string(value);
    for (int position = static_cast<int>(digits.size()) - 3; position > 0; position -= 3) {
        digits.insert(static_cast<size_t>(position), ".");
    }
    return digits;
}

bool parseDateKey(const std::string& value, int& key) {
    if (value.size() != 10 || value[2] != '-' || value[5] != '-') return false;
    for (size_t i = 0; i < value.size(); ++i) {
        if (i == 2 || i == 5) continue;
        if (value[i] < '0' || value[i] > '9') return false;
    }

    int day = (value[0] - '0') * 10 + (value[1] - '0');
    int month = (value[3] - '0') * 10 + (value[4] - '0');
    int year = (value[6] - '0') * 1000 + (value[7] - '0') * 100 +
               (value[8] - '0') * 10 + (value[9] - '0');
    if (year < 1900 || month < 1 || month > 12) return false;

    static const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (month == 2 && leapYear) maxDay = 29;
    if (day < 1 || day > maxDay) return false;

    key = year * 10000 + month * 100 + day;
    return true;
}

int todayDateKey() {
    std::time_t now = std::time(NULL);
    std::tm* localDate = std::localtime(&now);
    if (localDate == NULL) return 0;
    return (localDate->tm_year + 1900) * 10000 +
           (localDate->tm_mon + 1) * 100 + localDate->tm_mday;
}

int countRegisteredTeams(const std::string& tournamentId) {
    std::vector<std::string> lines = FileManager::readFile("data/participants.csv");
    int count = 0;
    for (const std::string& line : lines) {
        std::vector<std::string> columns = splitCsv(line);
        if (!columns.empty() && columns[0] == tournamentId) {
            ++count;
        }
    }
    return count;
}

void syncAccountStatus(const std::string& organizer, const std::string& tournamentId,
                       const std::string& status) {
    if (organizer.empty() || organizer == "-") return;
    std::string accountPath = "data/accounts/" + organizer + ".csv";
    std::vector<std::string> lines = FileManager::readFile(accountPath);
    if (lines.size() < 3) {
        std::cerr << "[ERROR] Tidak dapat menyinkronkan status ke file akun "
                  << accountPath << ".\n";
        return;
    }

    bool changed = false;
    bool found = false;
    for (size_t i = 3; i < lines.size(); ++i) {
        std::vector<std::string> columns = splitCsv(lines[i]);
        if (columns.size() >= 16 && columns[1] == tournamentId) {
            found = true;
            if (columns[15] != status) {
                columns[15] = status;
                lines[i] = joinCsv(columns);
                changed = true;
            }
        }
    }

    if (!found) {
        std::cerr << "[ERROR] Turnamen " << tournamentId
                  << " tidak ditemukan di file akun " << accountPath << ".\n";
        return;
    }
    if (changed && !FileManager::writeAll(accountPath, lines)) {
        std::cerr << "[ERROR] Status turnamen tidak berhasil disinkronkan ke "
                  << accountPath << ".\n";
    }
}
}

Tournament::Tournament()
    : tournamentId(""), name(""), game(""), maxSlots(0), venue("-"),
      registrationOpen("-"), registrationClose("-"), mainDate("-"), finishDate("-"),
      organizer("-"), targetBudget(0), sponsorAmount(0), registrationFee(0),
      prizePool(0), status("Closed"), firstPlace("-"), secondPlace("-"),
      thirdPlace("-"), rules("-"), detailedFormat(false) {}

Tournament::Tournament(std::string id, std::string tName, std::string tGame, int slots, std::string tStatus)
    : tournamentId(id), name(tName), game(tGame), maxSlots(slots),
      venue("-"), registrationOpen("-"), registrationClose("-"), mainDate("-"),
      finishDate("-"), organizer("-"), targetBudget(0), sponsorAmount(0),
      registrationFee(0), prizePool(0), status(tStatus), firstPlace("-"),
      secondPlace("-"), thirdPlace("-"), rules("-"), detailedFormat(false) {}

Tournament::Tournament(std::string id, std::string tName, std::string tGame, int slots,
                       std::string tVenue, std::string tRegistrationOpen,
                       std::string tRegistrationClose, std::string tMainDate,
                       std::string tFinishDate, std::string tOrganizer,
                       long long tTargetBudget, long long tSponsorAmount,
                       long long tRegistrationFee, long long tPrizePool,
                       std::string tStatus, std::string tFirstPlace,
                       std::string tSecondPlace, std::string tThirdPlace,
                       std::string tRules)
    : tournamentId(id), name(tName), game(tGame), maxSlots(slots),
      venue(tVenue), registrationOpen(tRegistrationOpen),
      registrationClose(tRegistrationClose), mainDate(tMainDate),
      finishDate(tFinishDate), organizer(tOrganizer), targetBudget(tTargetBudget),
      sponsorAmount(tSponsorAmount), registrationFee(tRegistrationFee),
      prizePool(tPrizePool), status(tStatus), firstPlace(tFirstPlace),
      secondPlace(tSecondPlace), thirdPlace(tThirdPlace),
      rules(tRules.empty() ? "-" : tRules), detailedFormat(true) {}

std::string Tournament::getId() const { return tournamentId; }
std::string Tournament::getName() const { return name; }
std::string Tournament::getGame() const { return game; }
int Tournament::getMaxSlots() const { return maxSlots; }
std::string Tournament::getVenue() const { return venue; }
std::string Tournament::getRegistrationOpen() const { return registrationOpen; }
std::string Tournament::getRegistrationClose() const { return registrationClose; }
std::string Tournament::getMainDate() const { return mainDate; }
std::string Tournament::getFinishDate() const { return finishDate; }
std::string Tournament::getOrganizer() const { return organizer; }
long long Tournament::getTargetBudget() const { return targetBudget; }
long long Tournament::getSponsorAmount() const { return sponsorAmount; }
long long Tournament::getRegistrationFee() const { return registrationFee; }
long long Tournament::getPrizePool() const { return prizePool; }
std::string Tournament::getStatus() const { return status; }
std::string Tournament::getFirstPlace() const { return firstPlace; }
std::string Tournament::getSecondPlace() const { return secondPlace; }
std::string Tournament::getThirdPlace() const { return thirdPlace; }
std::string Tournament::getRules() const { return rules; }
bool Tournament::hasDetailedFormat() const { return detailedFormat; }

void Tournament::setStatus(const std::string& newStatus) { status = newStatus; }
void Tournament::setName(const std::string& newName) { name = newName; }
void Tournament::setOrganizer(const std::string& newOrganizer) { organizer = newOrganizer; }

void Tournament::setRegistrationDates(const std::string& openDate, const std::string& closeDate) {
    registrationOpen = openDate;
    registrationClose = closeDate;
}

void Tournament::setMatchDates(const std::string& startDate, const std::string& endDate) {
    mainDate = startDate;
    finishDate = endDate;
}

void Tournament::setSponsorAmount(long long amount) { sponsorAmount = amount; }

void Tournament::setFinancials(long long fee, long long pool) {
    registrationFee = fee;
    prizePool = pool;
}

void Tournament::setWinners(const std::string& first, const std::string& second, const std::string& third) {
    firstPlace = first;
    secondPlace = second;
    thirdPlace = third;
}

void Tournament::setRules(const std::string& newRules) {
    rules = newRules.empty() ? "-" : newRules;
}
std::string Tournament::toCsvRow() const {
    if (!detailedFormat) {
        return tournamentId + "," + name + "," + game + "," +
               std::to_string(maxSlots) + "," + status;
    }

    std::vector<std::string> columns;
    columns.push_back(tournamentId);
    columns.push_back(name);
    columns.push_back(game);
    columns.push_back(std::to_string(maxSlots));
    columns.push_back(venue);
    columns.push_back(registrationOpen);
    columns.push_back(registrationClose);
    columns.push_back(mainDate);
    columns.push_back(finishDate);
    columns.push_back(organizer);
    columns.push_back(formatMoney(targetBudget));
    columns.push_back(formatMoney(sponsorAmount));
    columns.push_back(registrationFee == 0 ? "-" : formatMoney(registrationFee));
    columns.push_back(formatMoney(prizePool));
    columns.push_back(status);
    columns.push_back(firstPlace);
    columns.push_back(secondPlace);
    columns.push_back(thirdPlace);
    columns.push_back(rules.empty() ? "-" : rules);
    return joinCsv(columns);
}

std::string Tournament::toAccountCsvRow() const {
    return "," + toCsvRow();
}

std::vector<Tournament> Tournament::loadTournaments() {
    std::vector<Tournament> list;
    std::vector<std::string> lines = FileManager::readFile("data/tournament.csv");

    for (size_t lineNumber = 0; lineNumber < lines.size(); ++lineNumber) {
        std::vector<std::string> columns = splitCsv(lines[lineNumber]);
        if (columns.size() < 5 || columns[0] == "ID_Turnamen") continue;

        long long slotValue = 0;
        if (!parseUnsigned(columns[3], slotValue) ||
            slotValue > std::numeric_limits<int>::max()) {
            std::cerr << "[ERROR] Jumlah slot tidak valid pada baris tournament.csv "
                      << (lineNumber + 1) << ".\n";
            continue;
        }

        if (columns.size() >= 18) {
            long long targetBudget = 0;
            long long sponsorAmount = 0;
            long long registrationFee = 0;
            long long prizePool = 0;
            if (!parseMoney(columns[10], targetBudget) ||
                !parseMoney(columns[11], sponsorAmount) ||
                !parseMoney(columns[12], registrationFee) ||
                !parseMoney(columns[13], prizePool)) {
                std::cerr << "[ERROR] Nilai anggaran tidak valid pada baris tournament.csv "
                          << (lineNumber + 1) << ".\n";
                continue;
            }

            std::string loadedRules = (columns.size() >= 19 && !columns[18].empty()) ? columns[18] : "-";
            list.emplace_back(columns[0], columns[1], columns[2],
                              static_cast<int>(slotValue), columns[4], columns[5],
                              columns[6], columns[7], columns[8], columns[9],
                              targetBudget, sponsorAmount, registrationFee, prizePool,
                              columns[14], columns[15], columns[16], columns[17], loadedRules);
        } else {
            list.emplace_back(columns[0], columns[1], columns[2],
                              static_cast<int>(slotValue), columns[4]);
        }
    }
    return list;
}

bool Tournament::saveTournament(const Tournament& t) {
    return FileManager::appendToFile("data/tournament.csv", t.toCsvRow());
}

bool Tournament::updateAllTournaments(const std::vector<Tournament>& tournaments) {
    std::vector<std::string> lines;
    for (const Tournament& t : tournaments) {
        lines.push_back(t.toCsvRow());
    }
    return FileManager::writeAll("data/tournament.csv", lines);
}

void Tournament::refreshStatuses() {
    int today = todayDateKey();
    if (today == 0) {
        std::cerr << "[ERROR] Tanggal sistem tidak dapat dibaca; status turnamen tidak diperbarui.\n";
        return;
    }

    std::vector<std::string> lines = FileManager::readFile("data/tournament.csv");
    bool changed = false;
    std::vector<std::vector<std::string> > accountUpdates;
    for (size_t lineNumber = 0; lineNumber < lines.size(); ++lineNumber) {
        std::vector<std::string> columns = splitCsv(lines[lineNumber]);
        if (columns.size() < 18) continue;

        long long slotValue = 0;
        int openDate = 0;
        int closeDate = 0;
        int mainDate = 0;
        int finishDate = 0;
        if (!parseUnsigned(columns[3], slotValue) || slotValue <= 0 ||
            !parseDateKey(columns[5], openDate) ||
            !parseDateKey(columns[6], closeDate) ||
            !parseDateKey(columns[7], mainDate)) {
            std::cerr << "[ERROR] Data tanggal/slot tidak valid pada baris tournament.csv "
                      << (lineNumber + 1) << "; status dilewati.\n";
            continue;
        }
        if (columns[8] == "-") {
            finishDate = mainDate;
        } else if (!parseDateKey(columns[8], finishDate)) {
            std::cerr << "[ERROR] Tanggal selesai tidak valid pada baris tournament.csv "
                      << (lineNumber + 1) << "; status dilewati.\n";
            continue;
        }

        std::string calculatedStatus;
        if (columns[15] != "-" || columns[16] != "-" || columns[17] != "-") {
            calculatedStatus = "Selesai";
        } else if (today > finishDate) {
            calculatedStatus = "Selesai";
        } else if (today >= mainDate) {
            calculatedStatus = "Sedang Berlangsung";
        } else if (today < openDate) {
            calculatedStatus = "Segera Dibuka";
        } else if (today >= openDate && today <= closeDate &&
                   countRegisteredTeams(columns[0]) < slotValue) {
            calculatedStatus = "Open";
        } else {
            calculatedStatus = "Closed";
        }

        if (columns[14] != calculatedStatus) {
            columns[14] = calculatedStatus;
            lines[lineNumber] = joinCsv(columns);
            changed = true;
        }
        std::vector<std::string> accountUpdate;
        accountUpdate.push_back(columns[9]);
        accountUpdate.push_back(columns[0]);
        accountUpdate.push_back(calculatedStatus);
        accountUpdates.push_back(accountUpdate);
    }

    if (changed) {
        if (!FileManager::writeAll("data/tournament.csv", lines)) return;
    }
    for (const std::vector<std::string>& update : accountUpdates) {
        syncAccountStatus(update[0], update[1], update[2]);
    }
}

bool Tournament::isValidDate(const std::string& value) {
    int key = 0;
    return parseDateKey(value, key);
}

int Tournament::compareDates(const std::string& first, const std::string& second) {
    int firstKey = 0;
    int secondKey = 0;
    if (!parseDateKey(first, firstKey) || !parseDateKey(second, secondKey)) {
        return 0;
    }
    if (firstKey < secondKey) return -1;
    if (firstKey > secondKey) return 1;
    return 0;
}
