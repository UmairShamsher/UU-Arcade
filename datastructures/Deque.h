#ifndef DEQUE_H
#define DEQUE_H

#include <iostream>
using namespace std;

// =====================================================================
//  DEQUE (DOUBLE-ENDED QUEUE) using a DOUBLY LINKED LIST  -  Snake body
//  Insert and delete at BOTH ends:
//    insertFront  -> the snake moves: new head cell
//    deleteRear   -> the tail cell is removed (skipped when it eats)
//    insertRear   -> "Grow" power-up adds a cell at the tail
//    deleteFront  -> used when the snake is reset
//  Every operation is O(1) because we keep both front and rear, and every
//  node knows its prev and next.
// =====================================================================

struct DequeNode {
    int row;
    int col;
    DequeNode *prev;    // towards the front (head)
    DequeNode *next;    // towards the rear (tail)
};

class Deque {
    DequeNode *front;
    DequeNode *rear;
    int count;

public:
    Deque() {
        front = NULL;
        rear = NULL;
        count = 0;
    }
    ~Deque() { clear(); }

    DequeNode* getFront() { return front; }
    DequeNode* getRear() { return rear; }
    int size() { return count; }
    bool isEmpty() { return front == NULL; }

    // INSERT FRONT
    void insertFront(int row, int col) {
        DequeNode *newNode = new DequeNode;
        newNode->row = row;
        newNode->col = col;
        newNode->prev = NULL;
        newNode->next = front;           // new -> old front
        if (front != NULL)
            front->prev = newNode;       // old front <- new
        else
            rear = newNode;              // first node is also the rear
        front = newNode;
        count++;
    }

    // INSERT REAR
    void insertRear(int row, int col) {
        DequeNode *newNode = new DequeNode;
        newNode->row = row;
        newNode->col = col;
        newNode->next = NULL;
        newNode->prev = rear;            // old rear <- new
        if (rear != NULL)
            rear->next = newNode;        // old rear -> new
        else
            front = newNode;
        rear = newNode;
        count++;
    }

    // DELETE FRONT
    bool deleteFront() {
        if (front == NULL) return false;      // underflow
        DequeNode *temp = front;
        front = front->next;
        if (front != NULL) front->prev = NULL;
        else rear = NULL;                     // deque became empty
        delete temp;
        count--;
        return true;
    }

    // DELETE REAR - O(1) thanks to rear->prev
    bool deleteRear() {
        if (rear == NULL) return false;       // underflow
        DequeNode *temp = rear;
        rear = rear->prev;
        if (rear != NULL) rear->next = NULL;
        else front = NULL;
        delete temp;
        count--;
        return true;
    }

    // SEARCH: is (row, col) inside the deque?
    bool contains(int row, int col) {
        DequeNode *temp = front;
        while (temp != NULL) {
            if (temp->row == row && temp->col == col) return true;
            temp = temp->next;
        }
        return false;
    }

    void clear() {
        while (front != NULL) {
            DequeNode *temp = front;
            front = front->next;
            delete temp;
        }
        rear = NULL;
        count = 0;
    }
};

#endif
