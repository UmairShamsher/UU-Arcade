#ifndef MOVEQUEUE_H
#define MOVEQUEUE_H

#include <iostream>
using namespace std;

// =====================================================================
//  QUEUE (LINKED LIST)  -  FIFO
//  Tic-Tac-Toe: every move is enqueued in play order -> Replay button
//               dequeues them one by one (first move is shown first).
//  Neon Snake:  arrow-key presses are enqueued; the game dequeues one
//               direction per step, so fast key presses are not lost.
// =====================================================================

struct QueueNode {
    int value;
    QueueNode *next;
};

class MoveQueue {
    QueueNode *front;
    QueueNode *rear;
    int count;

public:
    MoveQueue() {
        front = NULL;
        rear = NULL;
        count = 0;
    }
    ~MoveQueue() { clear(); }

    QueueNode* getFront() { return front; }
    bool isEmpty() { return front == NULL; }
    int size() { return count; }

    // ENQUEUE at the rear
    void enqueue(int value) {
        QueueNode *newNode = new QueueNode;
        newNode->value = value;
        newNode->next = NULL;
        if (rear == NULL) {          // empty queue
            front = newNode;
            rear = newNode;
        } else {
            rear->next = newNode;    // old rear -> new
            rear = newNode;          // new is the rear
        }
        count++;
    }

    // DEQUEUE from the front. Returns -1 if the queue is empty.
    int dequeue() {
        if (front == NULL) return -1;
        QueueNode *temp = front;
        int value = temp->value;
        front = front->next;
        if (front == NULL) rear = NULL;   // queue became empty
        delete temp;
        count--;
        return value;
    }

    // PEEK front value (-1 if empty)
    int peekFront() {
        if (front == NULL) return -1;
        return front->value;
    }

    // REMOVE THE LAST value using only queue operations (used by Undo):
    // move (size - 1) values from front to rear, then dequeue the last one.
    int removeLast() {
        if (front == NULL) return -1;
        int n = count;
        for (int i = 0; i < n - 1; i++)
            enqueue(dequeue());
        return dequeue();
    }

    void clear() {
        while (front != NULL) {
            QueueNode *temp = front;
            front = front->next;
            delete temp;
        }
        rear = NULL;
        count = 0;
    }
};

#endif
