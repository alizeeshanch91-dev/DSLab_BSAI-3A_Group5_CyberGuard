#pragma once
#include "Event.h"

// PART 4 - Stack (via linked list) Holds reviewed alerts so we can undo later

struct StackNode 
{
    Alert data;
    StackNode* next;
};

class Stack 
{
private:
    StackNode* top;
    int count;

public:
    Stack();
    ~Stack();

    void push(Alert a);
    bool pop(Alert& a);
    bool getAt(int position, Alert& a);   // 0 = top, 1 = one below and so on
    bool isEmpty();
    int size();
};
