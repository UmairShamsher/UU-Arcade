#ifndef TUBESTACK_H
#define TUBESTACK_H

#include <iostream>
using namespace std;

// =====================================================================
//  STACK (ARRAY)  -  One Ball Sort tube
//  Only the top ball can be moved -> LIFO -> stack.
//  arr[] holds colour numbers, top = index of the top ball (-1 = empty).
// =====================================================================

class TubeStack {
    int *arr;
    int capacity;
    int top;

public:
    TubeStack(int size) {
        capacity = size;
        arr = new int[capacity];
        top = -1;
    }
    ~TubeStack() { delete[] arr; }

    bool isEmpty() { return top == -1; }
    bool isFull() { return top == capacity - 1; }
    int size() { return top + 1; }
    int getCapacity() { return capacity; }

    // PUSH: first increase top, then store the colour
    bool push(int colour) {
        if (isFull()) {
            cout << "Stack Overflow" << endl;
            return false;
        }
        arr[++top] = colour;
        return true;
    }

    // POP: return the top colour, then decrease top (-1 if empty)
    int pop() {
        if (isEmpty()) {
            cout << "Stack Underflow" << endl;
            return -1;
        }
        return arr[top--];
    }

    // PEEK: top colour without removing it (-1 if empty)
    int peek() {
        if (isEmpty()) return -1;
        return arr[top];
    }

    // Read the ball at position i (0 = bottom). Used only to draw the tube.
    int getAt(int i) {
        if (i < 0 || i > top) return -1;
        return arr[i];
    }

    void clear() { top = -1; }

    // SOLVED tube: empty, or full with only one colour
    bool isSolved() {
        if (isEmpty()) return true;
        if (!isFull()) return false;
        for (int i = 1; i <= top; i++) {
            if (arr[i] != arr[0]) return false;
        }
        return true;
    }
};

#endif
