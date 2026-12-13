#include "Database.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

bool Database::open(const QString &filePath) {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(filePath);
    if (!db.open()) {
        error = db.lastError().text();
        opened = false;
        return false;
    }
    QSqlQuery q;
    q.exec("CREATE TABLE IF NOT EXISTS players ("
           "id INTEGER PRIMARY KEY, name TEXT, password TEXT, games_played INTEGER,"
           "ballsort_wins INTEGER, ballsort_best INTEGER, ttt_wins INTEGER, snake_best INTEGER)");
    opened = true;
    return true;
}

// Load every row and insert it at the end of the singly linked list
int Database::loadPlayers(PlayerList &list) {
    if (!opened) return 0;
    int count = 0;
    QSqlQuery q("SELECT id, name, password, games_played, ballsort_wins, ballsort_best,"
                " ttt_wins, snake_best FROM players ORDER BY rowid");
    while (q.next()) {
        int id = q.value(0).toInt();
        if (list.insertAtEnd(id, q.value(1).toString().toStdString(),
                             q.value(2).toString().toStdString())) {
            PlayerNode *p = list.searchById(id);
            p->gamesPlayed  = q.value(3).toInt();
            p->ballSortWins = q.value(4).toInt();
            p->ballSortBest = q.value(5).toInt();
            p->tttWins      = q.value(6).toInt();
            p->snakeBest    = q.value(7).toInt();
            count++;
        }
    }
    return count;
}

// Rewrite the table by traversing the list: temp = head ... temp = temp->next
bool Database::savePlayers(PlayerList &list) {
    if (!opened) return false;
    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();
    QSqlQuery q;
    q.exec("DELETE FROM players");
    q.prepare("INSERT INTO players (id, name, password, games_played, ballsort_wins,"
              " ballsort_best, ttt_wins, snake_best) VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
    PlayerNode *temp = list.getHead();
    while (temp != NULL) {
        q.addBindValue(temp->id);
        q.addBindValue(QString::fromStdString(temp->name));
        q.addBindValue(QString::fromStdString(temp->password));
        q.addBindValue(temp->gamesPlayed);
        q.addBindValue(temp->ballSortWins);
        q.addBindValue(temp->ballSortBest);
        q.addBindValue(temp->tttWins);
        q.addBindValue(temp->snakeBest);
        if (!q.exec()) error = q.lastError().text();
        temp = temp->next;
    }
    return db.commit();
}
