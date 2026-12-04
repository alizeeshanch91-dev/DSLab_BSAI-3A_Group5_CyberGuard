#include "RuleEngine.h"

RuleEngine::RuleEngine() {
    failLimit = 5;
    bigDownloadMB = 500;
    blacklist.put("203.0.113.50", 1);
    blacklist.put("198.51.100.23", 1);
}

void RuleEngine::addToBlacklist(string ip) {
    blacklist.put(ip, 1);
}

bool RuleEngine::isBlacklisted(string ip) {
    return blacklist.contains(ip);
}

// Keeps the highest severity and joins all the reasons together
static void addReason(int& severity, string& reason, int newSeverity, string newReason) {
    if (newSeverity > severity) {
        severity = newSeverity;
    }
    if (reason != "") {
        reason = reason + "; ";
    }
    reason = reason + newReason;
}

bool RuleEngine::checkEvent(Event e, int& severity, string& reason) {
    severity = 0;
    reason = "";

    // Rule: blacklisted IP
    if (isBlacklisted(e.ip)) {
        addReason(severity, reason, 8, "Blacklisted IP");
    }

    if (e.type == "LOGIN_FAIL") {
        // Rule: many failed logins in a row
        int fails = failedLogins.increment(e.ip);
        if (fails >= failLimit) {
            addReason(severity, reason, 7, to_string(fails) + " failed logins in a row");
        }
    }
    else if (e.type == "LOGIN_OK") {
        // Rule: success right after many failures
        int fails = 0;
        failedLogins.get(e.ip, fails);
        if (fails >= failLimit) {
            addReason(severity, reason, 9, "Successful login after repeated failures");
        }
        failedLogins.put(e.ip, 0);

        // Rule: login at night
        if (e.hour < 6) {
            addReason(severity, reason, 4, "Login at odd hour");
        }
    }
    else if (e.type == "PORT_SCAN") {
        addReason(severity, reason, 6, "Port scan detected");
    }
    else if (e.type == "DOWNLOAD") {
        // Rule: very large download
        if (e.sizeMB >= bigDownloadMB) {
            addReason(severity, reason, 8, "Large download (" + to_string(e.sizeMB) + " MB)");
        }
    }

    return severity > 0;
}
