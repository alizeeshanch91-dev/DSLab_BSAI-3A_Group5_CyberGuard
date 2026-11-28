#include "Stack.h"

Stack::Stack() 
{
    top = NULL;
    count = 0;
}

Stack::~Stack() 
{
    Alert a;
    while (pop(a)) { }
}

void Stack::push(Alert a) 
{
    StackNode* node = new StackNode;
    node->data = a;
    node->next = top;
    top = node;
    count++;
}

bool Stack::pop(Alert& a) 
{
    if (top == NULL) 
        return false;
   
    StackNode* temp = top;
    a = temp->data;
    top = top->next;
    delete temp;
    count--;
    return true;
}

bool Stack::getAt(int position, Alert& a) 
{
    StackNode* current = top;
    while (current != NULL && position > 0) 
    {
        current = current->next;
        position--;
    }
    if (current == NULL) 
        return false;
    
    a = current->data;
    return true;
}

bool Stack::isEmpty() 
{
    return count == 0;
}

int Stack::size() 
{
    return count;
}
