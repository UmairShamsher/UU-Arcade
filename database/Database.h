#ifndef DATABASE_H
#define DATABASE_H

// ---------------------------------------------------------------------
//  Database (optional extension, SQLite).
//  The linked list is the real working data. The database only LOADS
//  the player list when the program starts and SAVES it after a change.
// ---------------------------------------------------------------------

#include <QString>
#include "PlayerList.h"

class Database {
public:
    bool open(const QString &filePath);
    bool isOpen() const { return opened; }
    QString lastError() const { return error; }

    int loadPlayers(PlayerList &list);     // database -> linked list
    bool savePlayers(PlayerList &list);    // linked list -> database (head to NULL)

private:
    bool opened = false;
    QString error;
};

#endif
