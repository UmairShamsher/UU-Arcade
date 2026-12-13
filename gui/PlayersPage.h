#ifndef PLAYERSPAGE_H
#define PLAYERSPAGE_H

#include "Page.h"
#include <QLineEdit>
#include <QTableWidget>

struct PlayerNode;

// Players screen: Add / Update / Delete / Search / Display on the
// SINGLY linked list (PlayerList). The table is rebuilt by traversing
// the list from head to NULL after every change.
class PlayersPage : public Page {
public:
    explicit PlayersPage(MainWindow *m);
    void refresh() override;

private:
    void showRows(PlayerNode *rows[], int count);
    void showAll();
    void doAdd();
    void doUpdate();
    void doDelete();
    void doSearch();
    void clearForm();
    void setMessage(const QString &text, bool error);
    void fillFormFromRow(int row);

    QLineEdit *idEdit;
    QLineEdit *nameEdit;
    QLineEdit *pwEdit;
    QLabel *message;
    QLineEdit *searchEdit;
    QTableWidget *table;
    QLabel *countLabel;
    QLabel *chainLabel;
};

#endif
