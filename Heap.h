#pragma once
#include "Event.h"

// PART 3 - Max Heap of alerts. Highest severity comes out first.
// If severity is the same, the older alert (smaller alertId) comes first.

class Heap {
private:
    Alert* data;
    int capacity;
    int count;

    bool isBefore(Alert a, Alert b);
    void grow();
    void moveUp(int i);
    void moveDown(int i);

public:
    Heap();
    ~Heap();

    void push(Alert a);
    bool pop(Alert& a);
    bool peek(Alert& a);
    int getAll(Alert out[]);      // copies every alert (not sorted)
    bool isEmpty();
    int size();
};
