#ifndef MOVESTACK_H
#define MOVESTACK_H

#include <iostream>
using namespace std;

// =====================================================================
//  STACK (LINKED LIST)  -  Undo
//  Ball Sort:   push(fromTube, toTube) after every move.
//  Tic-Tac-Toe: push(cell, symbol) after every move.
//  Undo pops the LAST move first (LIFO).
// =====================================================================

struct MoveNode {
    int from;      // Ball Sort: source tube   | Tic-Tac-Toe: cell 0-8
    int to;        // Ball Sort: target tube   | Tic-Tac-Toe: symbol ('X' / 'O')
    MoveNode *next;
};

class MoveStack {
    MoveNode *top;
    int count;

public:
    MoveStack() {
        top = NULL;
        count = 0;
    }
    ~MoveStack() { clear(); }

    MoveNode* getTop() { return top; }
    bool isEmpty() { return top == NULL; }
    int size() { return count; }

    // PUSH: new node points to the old top, then top moves to the new node
    void push(int from, int to) {
        MoveNode *newNode = new MoveNode;
        newNode->from = from;
        newNode->to = to;
        newNode->next = top;
        top = newNode;
        count++;
    }

    // POP: copy the top move into from / to, then delete the node.
    // Returns false on underflow (empty stack).
    bool pop(int &from, int &to) {
        if (top == NULL) {
            cout << "Stack Underflow" << endl;
            return false;
        }
        MoveNode *temp = top;
        from = temp->from;
        to = temp->to;
        top = top->next;
        delete temp;
        count--;
        return true;
    }

    void clear() {
        while (top != NULL) {
            MoveNode *temp = top;
            top = top->next;
            delete temp;
        }
        count = 0;
    }
};

#endif
