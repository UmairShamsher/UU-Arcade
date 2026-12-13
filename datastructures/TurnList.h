#ifndef TURNLIST_H
#define TURNLIST_H

#include <iostream>
#include <string>
using namespace std;

// =====================================================================
//  CIRCULAR LINKED LIST  -  Tic-Tac-Toe Turns
//  Nodes: Player X and Player O. "current" is whose turn it is.
//  After every move: current = current->next.
//  Why circular: the last node points back to the first, so after O
//  the turn automatically comes back to X (no special code needed).
// =====================================================================

struct TurnNode {
    char symbol;          // 'X' or 'O'
    string playerName;
    int playerId;         // 0 = Computer / Guest
    TurnNode *next;
};

class TurnList {
    TurnNode *head;
    TurnNode *current;

public:
    TurnList() {
        head = NULL;
        current = NULL;
    }
    ~TurnList() { clearAll(); }

    TurnNode* getHead() { return head; }
    TurnNode* getCurrent() { return current; }
    bool isEmpty() { return head == NULL; }

    // SEARCH by symbol (do-while: we must stop after one full round)
    TurnNode* searchBySymbol(char symbol) {
        if (head == NULL) return NULL;
        TurnNode *temp = head;
        do {
            if (temp->symbol == symbol) return temp;
            temp = temp->next;
        } while (temp != head);
        return NULL;
    }

    // INSERT AT END (circular). Returns false if the symbol already exists.
    bool addPlayer(char symbol, string name, int id) {
        if (searchBySymbol(symbol) != NULL) return false;   // duplicate

        TurnNode *newNode = new TurnNode;
        newNode->symbol = symbol;
        newNode->playerName = name;
        newNode->playerId = id;

        if (head == NULL) {                 // empty: node points to itself
            head = newNode;
            newNode->next = head;
            current = head;
            return true;
        }
        TurnNode *temp = head;
        while (temp->next != head)          // go to the last node
            temp = temp->next;
        temp->next = newNode;               // last -> new
        newNode->next = head;               // new -> head (circle)
        return true;
    }

    // UPDATE the player of a symbol
    bool updatePlayer(char symbol, string name, int id) {
        TurnNode *node = searchBySymbol(symbol);
        if (node == NULL) return false;
        node->playerName = name;
        node->playerId = id;
        return true;
    }

    // DELETE by symbol (circular delete)
    bool removePlayer(char symbol) {
        if (head == NULL) return false;

        TurnNode *last = head;
        while (last->next != head)          // find the last node
            last = last->next;

        TurnNode *prev = last;
        TurnNode *curr = head;
        do {
            if (curr->symbol == symbol) {
                if (curr->next == curr) {   // only one node
                    head = NULL;
                    current = NULL;
                } else {
                    prev->next = curr->next;              // skip the node
                    if (curr == head) head = curr->next;
                    if (curr == current) current = curr->next;
                }
                delete curr;
                return true;
            }
            prev = curr;
            curr = curr->next;
        } while (curr != head);
        return false;                       // not found
    }

    // NEXT TURN: the circle wraps from the last node to the first by itself
    void nextTurn() {
        if (current != NULL)
            current = current->next;
    }

    // PREVIOUS TURN: in a singly circular list, go forward (count - 1) times
    void previousTurn() {
        int n = countNodes();
        for (int i = 0; i < n - 1; i++)
            nextTurn();
    }

    // RESET: first player starts again
    void resetTurn() { current = head; }

    // ROTATE START: the next player becomes the first one (swap who starts)
    void rotateStart() {
        if (head != NULL) {
            head = head->next;
            current = head;
        }
    }

    // COUNT nodes (do-while, stop when back at head)
    int countNodes() {
        if (head == NULL) return 0;
        int count = 0;
        TurnNode *temp = head;
        do {
            count++;
            temp = temp->next;
        } while (temp != head);
        return count;
    }

    // DISPLAY
    void display() {
        if (head == NULL) {
            cout << "Turn list is empty" << endl;
            return;
        }
        TurnNode *temp = head;
        do {
            cout << temp->symbol << ":" << temp->playerName << " -> ";
            temp = temp->next;
        } while (temp != head);
        cout << "(back to " << head->symbol << ")" << endl;
    }

    // DELETE THE WHOLE LIST: break the circle first, then delete like a singly list
    void clearAll() {
        if (head == NULL) return;
        TurnNode *last = head;
        while (last->next != head)
            last = last->next;
        last->next = NULL;                  // break the circle
        while (head != NULL) {
            TurnNode *temp = head;
            head = head->next;
            delete temp;
        }
        current = NULL;
    }
};

#endif
