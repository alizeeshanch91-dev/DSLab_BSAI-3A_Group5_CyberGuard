#pragma once
#include <string>
using namespace std;

// PART 2 - Hash Table (chaining). Maps a string to a number.

struct HashNode {
    string key;
    int value;
    HashNode* next;
};

class HashTable {
private:
    HashNode** buckets;
    int bucketCount;
    int count;

    int hashFunc(string key);

public:
    HashTable(int size = 53);
    ~HashTable();

    void put(string key, int value);
    bool get(string key, int& value);
    bool contains(string key);
    int increment(string key);     // adds 1 and returns the new value
    int size();
};
