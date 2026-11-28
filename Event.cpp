#include <iostream>
#include "Event.h"

string severityLabel(int s) 
{
    if (s >= 9) 
        return "CRITICAL";
    else if (s >= 7) 
        return "HIGH";
    else if (s >= 5) 
        return "MEDIUM";
    else 
        return "LOW";
}

void printAlert(Alert a) 
{ // output the alert in a readable format (helper)
    cout << "Alert #" << a.alertId << " | " << severityLabel(a.severity)
         << " (" << a.severity << ") | Event " << a.event.id << " at ";
    if (a.event.hour < 10) 
        cout << "0";

    cout << a.event.hour << ":00 | " << a.event.ip << " | "
         << a.event.user << " -> " << a.event.server << " | "
         << a.event.type << endl;
    cout << "   Reason: " << a.reason << endl;

}
