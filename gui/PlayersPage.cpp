#include "PlayersPage.h"
#include "MainWindow.h"
#include "Validation.h"

#include <QHeaderView>
#include <QMessageBox>

using namespace Theme;

const int MAX_ROWS = 500;

PlayersPage::PlayersPage(MainWindow *m) : Page(m) {
    QVBoxLayout *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 4, 0);
    v->setSpacing(16);
    v->addWidget(makeHeader("Players",
                            "Register, update, delete and search player records.",
                            "<span style='color:#22e3ff'>SINGLY LINKED LIST</span>  head &rarr; node &rarr; ... &rarr; NULL",
                            "RECORDS", CYAN));

    QHBoxLayout *row = new QHBoxLayout;
    row->setSpacing(16);

    // ---------------- form card ----------------
    QFrame *form = makeCard();
    form->setFixedWidth(300);
    QVBoxLayout *f = new QVBoxLayout(form);
    f->setContentsMargins(20, 18, 20, 18);
    f->setSpacing(8);
    f->addWidget(makeLabel("Player Record", "H2"));
    f->addWidget(makeLabel("Click a row in the table to load it here.", "Muted"));
    f->addSpacing(6);
    f->addWidget(makeLabel("PLAYER ID", "Section"));
    idEdit = new QLineEdit;
    idEdit->setPlaceholderText("Unique number, e.g. 1004");
    f->addWidget(idEdit);
    f->addWidget(makeLabel("FULL NAME", "Section"));
    nameEdit = new QLineEdit;
    nameEdit->setPlaceholderText("e.g. Hassan Tariq");
    f->addWidget(nameEdit);
    f->addWidget(makeLabel("PASSWORD", "Section"));
    pwEdit = new QLineEdit;
    pwEdit->setEchoMode(QLineEdit::Password);
    pwEdit->setPlaceholderText("Required to add - optional to update");
    f->addWidget(pwEdit);
    f->addSpacing(8);

    QPushButton *addBtn = makeButton("Add Player", "primary");
    addBtn->setToolTip("PlayerList::insertAtEnd()  - duplicate IDs are rejected");
    addBtn->setMinimumHeight(42);
    f->addWidget(addBtn);
    QHBoxLayout *b2 = new QHBoxLayout;
    QPushButton *updBtn = makeButton("Update");
    updBtn->setToolTip("PlayerList::update()  - searchById, then change the fields");
    QPushButton *delBtn = makeButton("Delete", "danger");
    delBtn->setToolTip("PlayerList::deleteById()  - link around the node, then delete it");
    b2->addWidget(updBtn);
    b2->addWidget(delBtn);
    f->addLayout(b2);
    QPushButton *clrBtn = makeButton("Clear form");
    f->addWidget(clrBtn);

    message = new QLabel;
    message->setWordWrap(true);
    message->setMinimumHeight(44);
    f->addWidget(message);
    f->addStretch();

    row->addWidget(form);

    // ---------------- table card ----------------
    QFrame *tcard = makeCard();
    QVBoxLayout *t = new QVBoxLayout(tcard);
    t->setContentsMargins(18, 16, 18, 16);
    t->setSpacing(10);
    QHBoxLayout *sr = new QHBoxLayout;
    searchEdit = new QLineEdit;
    searchEdit->setPlaceholderText("Search by ID (exact) or name (any part)...");
    QPushButton *searchBtn = makeButton("Search", "primary");
    QPushButton *allBtn = makeButton("Show all");
    sr->addWidget(searchEdit, 1);
    sr->addWidget(searchBtn);
    sr->addWidget(allBtn);
    t->addLayout(sr);

    table = new QTableWidget(0, 7);
    table->setHorizontalHeaderLabels({ "ID", "Name", "Games", "Ball Sort Wins", "Ball Sort Best",
                                       "TTT Wins", "Snake Best" });
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table->setWordWrap(false);
    table->verticalHeader()->setDefaultSectionSize(40);
    t->addWidget(table, 1);

    QHBoxLayout *foot = new QHBoxLayout;
    countLabel = makeLabel("", "Muted");
    foot->addWidget(countLabel);
    foot->addStretch();
    t->addLayout(foot);
    chainLabel = new QLabel;
    chainLabel->setWordWrap(true);
    chainLabel->setStyleSheet("font-family:Consolas,'DejaVu Sans Mono',monospace; font-size:12px;"
                              "background: rgba(6,5,18,200); border:1px solid rgba(124,112,255,40); border-radius:10px; padding:8px 10px;");
    t->addWidget(chainLabel);
    row->addWidget(tcard, 1);
    v->addLayout(row, 1);

    connect(addBtn, &QPushButton::clicked, this, [this]() { doAdd(); });
    connect(updBtn, &QPushButton::clicked, this, [this]() { doUpdate(); });
    connect(delBtn, &QPushButton::clicked, this, [this]() { doDelete(); });
    connect(clrBtn, &QPushButton::clicked, this, [this]() { clearForm(); setMessage("", false); });
    connect(searchBtn, &QPushButton::clicked, this, [this]() { doSearch(); });
    connect(searchEdit, &QLineEdit::returnPressed, this, [this]() { doSearch(); });
    connect(allBtn, &QPushButton::clicked, this, [this]() {
        searchEdit->clear();
        showAll();
    });
    connect(table, &QTableWidget::cellClicked, this, [this](int r, int) { fillFormFromRow(r); });
}

void PlayersPage::refresh() {
    showAll();
}

void PlayersPage::setMessage(const QString &text, bool error) {
    message->setText(text);
    message->setStyleSheet(error ? "color:#ff8fa3; font-weight:600;" : "color:#9dff4f; font-weight:600;");
}

void PlayersPage::clearForm() {
    idEdit->clear();
    nameEdit->clear();
    pwEdit->clear();
    table->clearSelection();
}

// Put the given node pointers into the table
void PlayersPage::showRows(PlayerNode *rows[], int count) {
    table->setRowCount(count);
    for (int r = 0; r < count; r++) {
        PlayerNode *p = rows[r];
        QString name = QString::fromStdString(p->name);
        if (p == main->currentUser) name += "   (you)";
        QString cells[7] = {
            QString::number(p->id), name, QString::number(p->gamesPlayed),
            QString::number(p->ballSortWins), QString::number(p->ballSortBest),
            QString::number(p->tttWins), QString::number(p->snakeBest)
        };
        for (int c = 0; c < 7; c++) {
            QTableWidgetItem *it = new QTableWidgetItem(cells[c]);
            it->setTextAlignment(c == 1 ? int(Qt::AlignLeft | Qt::AlignVCenter) : int(Qt::AlignCenter));
            if (c == 0) it->setForeground(CYAN);
            if (p == main->currentUser && c == 1) it->setForeground(LIME);
            table->setItem(r, c, it);
        }
    }
}

// DISPLAY: traverse head -> NULL
void PlayersPage::showAll() {
    PlayerNode *rows[MAX_ROWS];
    int n = 0;
    PlayerNode *node = main->players.getHead();
    while (node != NULL && n < MAX_ROWS) {
        rows[n] = node;
        n++;
        node = node->next;
    }
    showRows(rows, n);
    int total = main->players.countNodes();
    countLabel->setText(n == 0 ? "The list is empty (head == NULL)."
                               : QString("Showing %1 of %2 players   -   countNodes() = %2").arg(n).arg(total));

    // draw the chain as text:  head -> [1001] -> [1002] -> NULL
    QString chain = "<span style='color:#8f8bb8'>head</span> &rarr; ";
    PlayerNode *temp = main->players.getHead();
    int k = 0;
    while (temp != NULL) {
        if (k < 12) chain += QString("<span style='color:#22e3ff'>[%1]</span> &rarr; ").arg(temp->id);
        else if (k == 12) chain += "<span style='color:#8f8bb8'>...</span> &rarr; ";
        temp = temp->next;
        k++;
    }
    chain += "<span style='color:#ff4d6d'>NULL</span>";
    chainLabel->setText(chain);
}

void PlayersPage::fillFormFromRow(int row) {
    QTableWidgetItem *it = table->item(row, 0);
    if (it == nullptr) return;
    PlayerNode *p = main->players.searchById(it->text().toInt());
    if (p == NULL) return;
    idEdit->setText(QString::number(p->id));
    nameEdit->setText(QString::fromStdString(p->name));
    pwEdit->clear();
    setMessage(QString("Loaded player %1 - edit and press Update, or Delete.").arg(p->id), false);
}

// ADD -> insertAtEnd
void PlayersPage::doAdd() {
    int id = 0;
    QString err = Validation::checkId(idEdit->text(), id);
    if (err.isEmpty()) err = Validation::checkName(nameEdit->text());
    if (err.isEmpty()) err = Validation::checkPassword(pwEdit->text());
    if (!err.isEmpty()) {
        setMessage(err, true);
        main->toast(err, TOAST_ERROR);
        return;
    }
    QString name = nameEdit->text().simplified();
    bool ok = main->players.insertAtEnd(id, name.toStdString(), hashPassword(pwEdit->text()).toStdString());
    main->logOp("SINGLY", QString("PlayerList::insertAtEnd(%1, \"%2\")").arg(id).arg(name), ok);
    if (!ok) {
        setMessage(QString("Duplicate entry: ID %1 is already in the list.").arg(id), true);
        main->toast("Duplicate player ID", TOAST_ERROR);
        return;
    }
    main->saveData();
    clearForm();
    showAll();
    setMessage(QString("Player %1 added at the end of the list.").arg(id), false);
    main->toast("Player added: " + name, TOAST_SUCCESS);
}

// UPDATE -> update(id, name, password)
void PlayersPage::doUpdate() {
    int id = 0;
    QString err = Validation::checkId(idEdit->text(), id);
    if (err.isEmpty()) err = Validation::checkName(nameEdit->text());
    if (err.isEmpty() && !pwEdit->text().isEmpty()) err = Validation::checkPassword(pwEdit->text());
    if (!err.isEmpty()) {
        setMessage(err, true);
        main->toast(err, TOAST_ERROR);
        return;
    }
    QString name = nameEdit->text().simplified();
    std::string pw = pwEdit->text().isEmpty() ? "" : hashPassword(pwEdit->text()).toStdString();
    bool ok = main->players.update(id, name.toStdString(), pw);
    main->logOp("SINGLY", QString("PlayerList::update(%1) -> searchById() then change fields").arg(id), ok);
    if (!ok) {
        setMessage(QString("Record not found: no player with ID %1.").arg(id), true);
        main->toast("Player not found", TOAST_ERROR);
        return;
    }
    main->saveData();
    main->refreshUserChip();
    showAll();
    setMessage(QString("Player %1 updated%2.").arg(id).arg(pw.empty() ? "" : " (new password saved)"), false);
    main->toast("Player updated", TOAST_SUCCESS);
}

// DELETE -> deleteById
void PlayersPage::doDelete() {
    int id = 0;
    QString err = Validation::checkId(idEdit->text(), id);
    if (!err.isEmpty()) {
        setMessage(err, true);
        return;
    }
    PlayerNode *p = main->players.searchById(id);
    if (p == NULL) {
        main->logOp("SINGLY", QString("PlayerList::searchById(%1) -> NULL").arg(id), false);
        setMessage(QString("Record not found: no player with ID %1.").arg(id), true);
        main->toast("Player not found", TOAST_ERROR);
        return;
    }
    if (p == main->currentUser) {
        setMessage("You cannot delete the player who is logged in.", true);
        main->toast("Can't delete the logged-in player", TOAST_ERROR);
        return;
    }
    QString name = QString::fromStdString(p->name);
    if (QMessageBox::question(this, "Delete player",
                              QString("Delete %1 (ID %2)?\nThis removes the node from the linked list.").arg(name).arg(id))
        != QMessageBox::Yes)
        return;
    bool ok = main->players.deleteById(id);
    main->logOp("SINGLY", QString("PlayerList::deleteById(%1) -> temp->next = del->next; delete del").arg(id), ok);
    main->saveData();
    clearForm();
    showAll();
    setMessage(QString("Player %1 deleted.").arg(id), false);
    main->toast("Player deleted: " + name, TOAST_SUCCESS);
}

// SEARCH -> searchById (digits) or searchByName (text)
void PlayersPage::doSearch() {
    QString key = searchEdit->text().trimmed();
    if (key.isEmpty()) {
        setMessage("Type an ID or a name to search.", true);
        return;
    }
    PlayerNode *rows[MAX_ROWS];
    int n = 0;
    bool digits = true;
    for (int i = 0; i < key.length(); i++)
        if (!key[i].isDigit()) digits = false;

    if (digits && key.length() <= 9) {
        PlayerNode *p = main->players.searchById(key.toInt());
        main->logOp("SINGLY", QString("PlayerList::searchById(%1)").arg(key), p != NULL);
        if (p != NULL) rows[n++] = p;
    } else {
        n = main->players.searchByName(key.toStdString(), rows, MAX_ROWS);
        main->logOp("SINGLY", QString("PlayerList::searchByName(\"%1\") -> %2 match(es)").arg(key).arg(n), n > 0);
    }
    showRows(rows, n);
    countLabel->setText(QString("Search \"%1\": %2 match(es)").arg(key).arg(n));
    if (n == 0) {
        setMessage(QString("No player matches \"%1\".").arg(key), true);
        main->toast("No matching player", TOAST_ERROR);
    } else {
        setMessage(QString("Found %1 player(s).").arg(n), false);
    }
}
