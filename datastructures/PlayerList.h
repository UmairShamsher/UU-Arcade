#ifndef PLAYERLIST_H
#define PLAYERLIST_H

#include <iostream>
#include <string>
using namespace std;

// =====================================================================
//  SINGLY LINKED LIST  -  Player Records
//  Used for: register, login, search, update, delete, display players.
//  Why singly: records are added, removed and read in one direction
//  (head -> NULL), so one "next" pointer is enough.
// =====================================================================

struct PlayerNode {
    int id;              // unique player ID (duplicates are rejected)
    string name;
    string password;     // saved as a hash, never as plain text
    int gamesPlayed;
    int ballSortWins;
    int ballSortBest;    // highest Ball Sort score
    int tttWins;         // Tic-Tac-Toe wins
    int snakeBest;       // highest Neon Snake score
    PlayerNode *next;
};

// small helper: make a string lowercase (for name search)
inline string toLowerText(string s) {
    for (int i = 0; i < (int)s.length(); i++)
        s[i] = tolower(s[i]);
    return s;
}

class PlayerList {
    PlayerNode *head;

public:
    PlayerList() { head = NULL; }
    ~PlayerList() { clearAll(); }

    PlayerNode* getHead() { return head; }
    bool isEmpty() { return head == NULL; }

    // SEARCH by ID: walk from head to NULL, return the node (or NULL)
    PlayerNode* searchById(int id) {
        PlayerNode *temp = head;
        while (temp != NULL) {
            if (temp->id == id) return temp;
            temp = temp->next;
        }
        return NULL;
    }

    // SEARCH by name (part of the name, any case).
    // All matches are copied into results[]; returns how many were found.
    int searchByName(string key, PlayerNode *results[], int maxResults) {
        int found = 0;
        key = toLowerText(key);
        PlayerNode *temp = head;
        while (temp != NULL && found < maxResults) {
            if (toLowerText(temp->name).find(key) != string::npos) {
                results[found] = temp;
                found++;
            }
            temp = temp->next;
        }
        return found;
    }

    // INSERT AT END (register a player). Returns false if the ID already exists.
    bool insertAtEnd(int id, string name, string password) {
        if (searchById(id) != NULL) return false;      // duplicate ID

        PlayerNode *newNode = new PlayerNode;
        newNode->id = id;
        newNode->name = name;
        newNode->password = password;
        newNode->gamesPlayed = 0;
        newNode->ballSortWins = 0;
        newNode->ballSortBest = 0;
        newNode->tttWins = 0;
        newNode->snakeBest = 0;
        newNode->next = NULL;

        if (head == NULL) {                    // empty list
            head = newNode;
            return true;
        }
        PlayerNode *temp = head;
        while (temp->next != NULL)             // go to the last node
            temp = temp->next;
        temp->next = newNode;                  // attach after last node
        return true;
    }

    // DELETE by ID. Returns false if the ID is not in the list.
    bool deleteById(int id) {
        if (head == NULL) return false;        // empty list

        if (head->id == id) {                  // player is the head
            PlayerNode *temp = head;
            head = head->next;
            delete temp;
            return true;
        }
        PlayerNode *temp = head;
        while (temp->next != NULL && temp->next->id != id)
            temp = temp->next;                 // stop BEFORE the player
        if (temp->next == NULL) return false;  // not found

        PlayerNode *del = temp->next;
        temp->next = del->next;                // skip the player
        delete del;
        return true;
    }

    // UPDATE name and/or password. Empty newPassword keeps the old one.
    bool update(int id, string newName, string newPassword) {
        PlayerNode *p = searchById(id);
        if (p == NULL) return false;
        p->name = newName;
        if (newPassword != "") p->password = newPassword;
        return true;
    }

    // LOGIN: find the ID, then compare the password
    PlayerNode* login(int id, string password) {
        PlayerNode *p = searchById(id);
        if (p != NULL && p->password == password) return p;
        return NULL;
    }

    // COUNT nodes
    int countNodes() {
        int count = 0;
        PlayerNode *temp = head;
        while (temp != NULL) {
            count++;
            temp = temp->next;
        }
        return count;
    }

    // Points (used for the player's level on the Home screen)
    static int points(PlayerNode *p) {
        return p->ballSortWins * 10 + p->tttWins * 15 + p->snakeBest;
    }

    // DISPLAY (console version, useful for testing)
    void display() {
        PlayerNode *temp = head;
        while (temp != NULL) {
            cout << temp->id << ":" << temp->name << " -> ";
            temp = temp->next;
        }
        cout << "NULL" << endl;
    }

    // DELETE THE WHOLE LIST: move head first, then delete the old one
    void clearAll() {
        while (head != NULL) {
            PlayerNode *temp = head;
            head = head->next;
            delete temp;
        }
    }
};

#endif
