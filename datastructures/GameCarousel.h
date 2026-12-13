#ifndef GAMECAROUSEL_H
#define GAMECAROUSEL_H

#include <string>
using namespace std;

// =====================================================================
//  CIRCULAR LINKED LIST  -  Home Screen Game Carousel
//  Each node is one game card. The arrows on the Home page call
//  next() / previous(). After the last game comes the first again.
// =====================================================================

struct GameCardNode {
    string title;
    string tagline;
    string dataStructures;   // which structures this game uses
    int pageIndex;           // which GUI page opens when "Play" is pressed
    GameCardNode *next;
};

class GameCarousel {
    GameCardNode *head;
    GameCardNode *current;

public:
    GameCarousel() {
        head = NULL;
        current = NULL;
    }
    ~GameCarousel() { clearAll(); }

    GameCardNode* getHead() { return head; }
    GameCardNode* getCurrent() { return current; }

    // INSERT AT END (circular)
    void addGame(string title, string tagline, string ds, int pageIndex) {
        GameCardNode *newNode = new GameCardNode;
        newNode->title = title;
        newNode->tagline = tagline;
        newNode->dataStructures = ds;
        newNode->pageIndex = pageIndex;

        if (head == NULL) {               // empty: points to itself
            head = newNode;
            newNode->next = head;
            current = head;
            return;
        }
        GameCardNode *temp = head;
        while (temp->next != head)        // go to the last node
            temp = temp->next;
        temp->next = newNode;
        newNode->next = head;
    }

    // NEXT card (wraps around automatically)
    void next() {
        if (current != NULL) current = current->next;
    }

    // PREVIOUS card: walk around the circle until the node BEFORE current
    void previous() {
        if (current == NULL) return;
        GameCardNode *temp = current;
        while (temp->next != current)
            temp = temp->next;
        current = temp;
    }

    // POSITION of current (1 = first)
    int currentPosition() {
        if (head == NULL) return 0;
        int pos = 1;
        GameCardNode *temp = head;
        while (temp != current) {
            pos++;
            temp = temp->next;
        }
        return pos;
    }

    int countNodes() {
        if (head == NULL) return 0;
        int count = 0;
        GameCardNode *temp = head;
        do {
            count++;
            temp = temp->next;
        } while (temp != head);
        return count;
    }

    void clearAll() {
        if (head == NULL) return;
        GameCardNode *last = head;
        while (last->next != head)
            last = last->next;
        last->next = NULL;                // break the circle
        while (head != NULL) {
            GameCardNode *temp = head;
            head = head->next;
            delete temp;
        }
        current = NULL;
    }
};

#endif
