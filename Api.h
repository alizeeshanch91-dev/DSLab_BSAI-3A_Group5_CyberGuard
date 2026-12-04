#pragma once
#include <string>
using namespace std;

// Turns one browser request into an answer.
// status and contentType are filled in for the caller.
string handleRequest(string method, string path, string query, bool hasToken,
                     int& status, string& contentType);
