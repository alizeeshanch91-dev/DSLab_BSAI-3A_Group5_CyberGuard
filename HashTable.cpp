#include "HashTable.h"

HashTable::HashTable(int size) {
    bucketCount = size;
    count = 0;
    buckets = new HashNode*[bucketCount];
    for (int i = 0; i < bucketCount; i++) {
        buckets[i] = NULL;
    }
}

HashTable::~HashTable() {
    for (int i = 0; i < bucketCount; i++) {
        HashNode* current = buckets[i];
        while (current != NULL) {
            HashNode* temp = current;
            current = current->next;
            delete temp;
        }
    }
    delete[] buckets;
}

int HashTable::hashFunc(string key) {
    int h = 0;
    for (int i = 0; i < (int)key.length(); i++) {
        h = (h * 31 + (unsigned char)key[i]) % bucketCount;
    }
    return h;
}

void HashTable::put(string key, int value) {
    int index = hashFunc(key);

    HashNode* current = buckets[index];
    while (current != NULL) {
        if (current->key == key) {
            current->value = value;
            return;
        }
        current = current->next;
    }

    HashNode* node = new HashNode;
    node->key = key;
    node->value = value;
    node->next = buckets[index];
    buckets[index] = node;
    count++;
}

bool HashTable::get(string key, int& value) {
    int index = hashFunc(key);

    HashNode* current = buckets[index];
    while (current != NULL) {
        if (current->key == key) {
            value = current->value;
            return true;
        }
        current = current->next;
    }
    return false;
}

bool HashTable::contains(string key) {
    int value;
    return get(key, value);
}

int HashTable::increment(string key) {
    int value = 0;
    get(key, value);
    value++;
    put(key, value);
    return value;
}

int HashTable::size() {
    return count;
}
