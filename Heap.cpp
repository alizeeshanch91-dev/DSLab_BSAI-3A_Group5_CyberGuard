#include "Heap.h"

Heap::Heap() {
    capacity = 16;
    count = 0;
    data = new Alert[capacity];
}

Heap::~Heap() {
    delete[] data;
}

// true if a should come out before b
bool Heap::isBefore(Alert a, Alert b) {
    if (a.severity != b.severity) {
        return a.severity > b.severity;
    }
    return a.alertId < b.alertId;
}

void Heap::grow() {
    Alert* bigger = new Alert[capacity * 2];
    for (int i = 0; i < count; i++) {
        bigger[i] = data[i];
    }
    delete[] data;
    data = bigger;
    capacity = capacity * 2;
}

void Heap::moveUp(int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (isBefore(data[i], data[parent])) {
            Alert temp = data[i];
            data[i] = data[parent];
            data[parent] = temp;
            i = parent;
        }
        else {
            break;
        }
    }
}

void Heap::moveDown(int i) {
    while (true) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int best = i;

        if (left < count && isBefore(data[left], data[best])) {
            best = left;
        }
        if (right < count && isBefore(data[right], data[best])) {
            best = right;
        }

        if (best == i) {
            break;
        }
        Alert temp = data[i];
        data[i] = data[best];
        data[best] = temp;
        i = best;
    }
}

void Heap::push(Alert a) {
    if (count == capacity) {
        grow();
    }
    data[count] = a;
    moveUp(count);
    count++;
}

bool Heap::pop(Alert& a) {
    if (count == 0) {
        return false;
    }
    a = data[0];
    count--;
    data[0] = data[count];
    moveDown(0);
    return true;
}

bool Heap::peek(Alert& a) {
    if (count == 0) {
        return false;
    }
    a = data[0];
    return true;
}

int Heap::getAll(Alert out[]) {
    for (int i = 0; i < count; i++) {
        out[i] = data[i];
    }
    return count;
}

bool Heap::isEmpty() {
    return count == 0;
}

int Heap::size() {
    return count;
}
