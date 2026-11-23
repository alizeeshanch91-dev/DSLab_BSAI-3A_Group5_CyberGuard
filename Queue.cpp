#include "Queue.h"

Queue::Queue() {
    front = NULL;
    rear = NULL;
    count = 0;
}

Queue::~Queue() {
    Event e;
    while (dequeue(e)) {
    }
}

void Queue::enqueue(Event e) {
    QueueNode* node = new QueueNode;
    node->data = e;
    node->next = NULL;

    if (rear == NULL) {
        front = node;
        rear = node;
    }
    else {
        rear->next = node;
        rear = node;
    }
    count++;
}

bool Queue::dequeue(Event& e) {
    if (front == NULL) {
        return false;
    }
    QueueNode* temp = front;
    e = temp->data;
    front = front->next;
    if (front == NULL) {
        rear = NULL;
    }
    delete temp;
    count--;
    return true;
}

bool Queue::isEmpty() {
    return count == 0;
}

int Queue::size() {
    return count;
}
