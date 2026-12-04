#pragma once
#include "Event.h"
#include "HashTable.h"

// PART 2 - Rules. Uses two hash tables: blacklist and failed login counts.

class RuleEngine {
private:
    HashTable blacklist;
    HashTable failedLogins;
    int failLimit;
    int bigDownloadMB;

public:
    RuleEngine();

    void addToBlacklist(string ip);
    bool isBlacklisted(string ip);

    // returns true if the event is suspicious
    bool checkEvent(Event e, int& severity, string& reason);
};
