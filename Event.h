#pragma once
#include <string>
using namespace std;

// Shared by everyone: Event and Alert (others use this)

struct Event 
{
    int id;
    int hour;
    string ip;
    string user;
    string server;
    string type;    // LOGIN_OK, LOGIN_FAIL, PORT_SCAN, FILE_ACCESS, DOWNLOAD (the sample event logs have these values)
    int sizeMB;
};

struct Alert 
{
    int alertId;
    Event event;
    int severity;   // 1 to 10
    string reason;
};

string severityLabel(int s);
void printAlert(Alert a);
