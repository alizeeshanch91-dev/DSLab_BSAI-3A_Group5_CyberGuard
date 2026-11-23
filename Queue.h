#pragma once
#include "Event.h"

// PART 1 - Queue. Holds incoming events, first in first out.

struct QueueNode {
    Event data;
    QueueNode* next;
};

class Queue {
private:
    QueueNode* front;
    QueueNode* rear;
    int count;

public:
    Queue();
    ~Queue();

    void enqueue(Event e);
    bool dequeue(Event& e);
    bool isEmpty();
    int size();
};
