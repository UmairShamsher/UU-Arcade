#ifndef CIRCULARQUEUE_H
#define CIRCULARQUEUE_H

#include <iostream>
using namespace std;

// =====================================================================
//  CIRCULAR QUEUE (ARRAY)  -  Neon Snake key buffer
//  The arrow keys you press are stored here and the game takes ONE
//  key per step (FIFO), so quick turns are never lost.
//  The buffer has a fixed size, so the array is used as a circle:
//      Enqueue: rear  = (rear + 1)  % size
//      Dequeue: front = (front + 1) % size
//  Empty: front == -1        Full: (rear + 1) % size == front
// =====================================================================

const int MAX_CQ = 16;

class CircularQueue {
    int que[MAX_CQ];
    int size;
    int front;
    int rear;

public:
    CircularQueue(int s) {
        size = (s > MAX_CQ) ? MAX_CQ : s;
        front = -1;
        rear = -1;
    }

    bool IsEmpty() { return front == -1; }
    bool IsFull() { return (rear + 1) % size == front; }
    int getSize() { return size; }
    int getFront() { return front; }
    int getRear() { return rear; }
    int valueAt(int index) { return que[index]; }   // used only to draw the circle

    // ENQUEUE at the rear (returns false when the queue is full)
    bool Enqueue(int x) {
        if (IsFull()) {
            cout << "Queue is already full" << endl;
            return false;
        }
        if (IsEmpty()) front = rear = 0;
        else rear = (rear + 1) % size;
        que[rear] = x;
        return true;
    }

    // DEQUEUE from the front (returns -1 on underflow)
    int Dequeue() {
        if (IsEmpty()) {
            cout << "Underflow" << endl;
            return -1;
        }
        int val = que[front];
        if (front == rear) front = rear = -1;    // last element removed
        else front = (front + 1) % size;
        return val;
    }

    int Peek() {
        if (IsEmpty()) return -1;
        return que[front];
    }

    // how many elements are waiting
    int count() {
        if (IsEmpty()) return 0;
        if (rear >= front) return rear - front + 1;
        return size - front + rear + 1;
    }

    // DISPLAY: start at front, move with p = (p + 1) % size, stop after rear
    void display() {
        if (IsEmpty()) {
            cout << "Queue is empty" << endl;
            return;
        }
        int p = front;
        while (true) {
            cout << que[p] << " ";
            if (p == rear) break;
            p = (p + 1) % size;
        }
        cout << endl;
    }

    void clear() { front = rear = -1; }
};

#endif
