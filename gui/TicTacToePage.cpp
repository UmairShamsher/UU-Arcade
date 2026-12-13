#include "TicTacToePage.h"
#include "MainWindow.h"
#include "DSViewPage.h"
#include "Effects.h"

#include <QMessageBox>
#include <QRandomGenerator>

using namespace Theme;

static const int LINES[8][3] = {
    {0,1,2}, {3,4,5}, {6,7,8},      // rows
    {0,3,6}, {1,4,7}, {2,5,8},      // columns
    {0,4,8}, {2,4,6}                // diagonals
};

const int COMPUTER_ID = -1;
const int GUEST_ID = 0;

// ---------------------------------------------------------------------
//  Board view: draws the 3x3 grid, animates the marks, reports clicks
// ---------------------------------------------------------------------
class TttBoard : public QWidget {
public:
    explicit TttBoard(TicTacToePage *p) : page(p) {
        setMinimumSize(330, 330);
        setMouseTracking(true);
        setCursor(Qt::PointingHandCursor);
        for (int i = 0; i < 9; i++) grow[i] = 1;
        timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() {
            if (!isVisible()) return;
            bool busy = particles.isActive() || lineGrow < 1;
            for (int i = 0; i < 9; i++) {
                if (grow[i] < 1) { grow[i] = qMin(1.0, grow[i] + 0.07); busy = true; }
            }
            if (lineGrow < 1 && page->isOver()) lineGrow = qMin(1.0, lineGrow + 0.05);
            pulse += 0.06;
            particles.update(0.016);
            if (busy || page->isOver()) update();
        });
        timer->start(16);
    }
    ParticleSystem particles;
    void markPlaced(int c) { grow[c] = 0; }
    void resetLine() { lineGrow = 0; }
    QRectF gridRect() {
        double size = qMin(width(), height()) - 30;
        return QRectF((width() - size) / 2, (height() - size) / 2, size, size);
    }
    QPointF cellCentre(int c) {
        QRectF g = gridRect();
        double cs = g.width() / 3;
        return QPointF(g.left() + (c % 3 + 0.5) * cs, g.top() + (c / 3 + 0.5) * cs);
    }

protected:
    int cellAt(QPointF pos) {
        QRectF g = gridRect();
        if (!g.contains(pos)) return -1;
        int c = int((pos.x() - g.left()) / (g.width() / 3));
        int r = int((pos.y() - g.top()) / (g.height() / 3));
        if (c > 2) c = 2;
        if (r > 2) r = 2;
        return r * 3 + c;
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        int c = cellAt(eventPos(e));
        if (c != hover) { hover = c; update(); }
    }
    void leaveEvent(QEvent *) override { hover = -1; update(); }
    void mousePressEvent(QMouseEvent *e) override {
        int c = cellAt(eventPos(e));
        if (c >= 0) page->cellClicked(c);
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QRectF g = gridRect();
        double cs = g.width() / 3;

        // cell tiles
        for (int i = 0; i < 9; i++) {
            QRectF c(g.left() + (i % 3) * cs, g.top() + (i / 3) * cs, cs, cs);
            bool hv = (i == hover && page->isStarted() && !page->isOver() && page->cell(i) == ' ');
            p.setPen(Qt::NoPen);
            p.setBrush(hv ? QColor(139, 92, 246, 50) : QColor(255, 255, 255, 6));
            p.drawRoundedRect(c.adjusted(9, 9, -9, -9), 18, 18);
        }

        // neon grid
        for (int k = 3; k >= 0; k--) {
            QColor c = PURPLE;
            c.setAlpha(k == 0 ? 230 : 35);
            p.setPen(QPen(c, 4 + k * 5, Qt::SolidLine, Qt::RoundCap));
            for (int i = 1; i < 3; i++) {
                p.drawLine(QPointF(g.left() + i * cs, g.top() + 10), QPointF(g.left() + i * cs, g.bottom() - 10));
                p.drawLine(QPointF(g.left() + 10, g.top() + i * cs), QPointF(g.right() - 10, g.top() + i * cs));
            }
        }

        // X and O, drawn stroke by stroke while grow[i] goes 0 -> 1
        for (int i = 0; i < 9; i++) {
            char ch = page->cell(i);
            if (ch == ' ') continue;
            QRectF cell(g.left() + (i % 3) * cs, g.top() + (i / 3) * cs, cs, cs);
            QRectF in = cell.adjusted(cs * 0.24, cs * 0.24, -cs * 0.24, -cs * 0.24);
            QColor col = (ch == 'X') ? CYAN : MAGENTA;
            double t = grow[i];
            for (int k = 3; k >= 0; k--) {
                QColor c = col;
                c.setAlpha(k == 0 ? 255 : 40);
                p.setPen(QPen(c, 9 + k * 6, Qt::SolidLine, Qt::RoundCap));
                p.setBrush(Qt::NoBrush);
                if (ch == 'X') {
                    double t1 = qMin(1.0, t * 2), t2 = qMax(0.0, t * 2 - 1);
                    p.drawLine(in.topLeft(), in.topLeft() + (in.bottomRight() - in.topLeft()) * t1);
                    if (t2 > 0) p.drawLine(in.topRight(), in.topRight() + (in.bottomLeft() - in.topRight()) * t2);
                } else {
                    p.drawArc(in, 90 * 16, int(-360 * 16 * t));
                }
            }
            QFont f;
            f.setPixelSize(11);
            p.setFont(f);
            p.setPen(QColor(111, 106, 158));
            p.drawText(cell.adjusted(14, 12, -10, -6), Qt::AlignTop | Qt::AlignLeft, QString::number(i + 1));
        }

        // winning line grows across
        if (page->isOver() && !page->isReplaying() && page->winCell(0) >= 0) {
            QPointF pa = cellCentre(page->winCell(0)), pb = cellCentre(page->winCell(2));
            QPointF pe = pa + (pb - pa) * lineGrow;
            double glow = 0.5 + 0.5 * qSin(pulse * 2);
            for (int k = 3; k >= 0; k--) {
                QColor c = LIME;
                c.setAlpha(k == 0 ? 255 : int(40 + 30 * glow));
                p.setPen(QPen(c, 8 + k * 7, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(pa, pe);
            }
        }

        if (!page->isStarted()) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(8, 7, 24, 200));
            p.drawRoundedRect(g, 22, 22);
            QFont f;
            f.setPixelSize(26);
            f.setBold(true);
            p.setFont(f);
            drawGlowText(p, g, Qt::AlignCenter, "Choose an opponent\nand press START MATCH", CYAN);
        }
        particles.draw(p);
    }

private:
    TicTacToePage *page;
    QTimer *timer;
    int hover = -1;
    double grow[9];
    double lineGrow = 1;
    double pulse = 0;
};

// ---------------------------------------------------------------------
//  Turn ring: draws the CIRCULAR linked list (X -> O -> back to X)
// ---------------------------------------------------------------------
class TurnRing : public QWidget {
public:
    explicit TurnRing(TicTacToePage *p) : page(p) { setFixedHeight(170); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        TurnList *list = page->turnList();
        int n = list->countNodes();
        QPointF centre(width() / 2.0, height() / 2.0 + 4);
        if (n == 0) {
            p.setPen(MUTED);
            p.drawText(rect(), Qt::AlignCenter, "head = NULL\n(start a match)");
            return;
        }
        double R = width() / 2.0 - 50;
        QPointF pos[8];
        for (int i = 0; i < n && i < 8; i++) {
            double ang = PI + i * 2 * PI / n;
            pos[i] = centre + QPointF(R * qCos(ang), R * qSin(ang));
        }
        // the top arc goes left -> right, the bottom arc comes back right -> left
        for (int i = 0; i < n; i++) {
            QPointF a = pos[i], b = pos[(i + 1) % n];
            double side = (i == 0) ? -1 : 1;
            double dir = (b.x() > a.x()) ? 1 : -1;
            QPointF start = a + QPointF(dir * 30, side * 25);
            QPointF end = b + QPointF(-dir * 30, side * 25);
            QPointF bend((start.x() + end.x()) / 2, a.y() + side * 70);
            QPainterPath path(start);
            path.quadTo(bend, end);
            QColor c = (i == n - 1) ? LIME : QColor(143, 139, 184);
            p.setPen(QPen(c, 2, i == n - 1 ? Qt::DashLine : Qt::SolidLine));
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
            QPointF d = end - path.pointAtPercent(0.9);
            double len = qSqrt(d.x() * d.x() + d.y() * d.y());
            if (len > 0) {
                d /= len;
                QPointF perp(-d.y(), d.x());
                QPolygonF head;
                head << end << end - d * 10 + perp * 5 << end - d * 10 - perp * 5;
                p.setPen(Qt::NoPen);
                p.setBrush(c);
                p.drawPolygon(head);
            }
            QFont f;
            f.setPixelSize(10);
            p.setFont(f);
            p.setPen(c);
            p.drawText(QRectF(bend.x() - 70, (start.y() + bend.y()) / 2 + (side < 0 ? -16 : 4), 140, 14),
                       Qt::AlignCenter, i == n - 1 ? "last->next = head" : "next");
        }
        TurnNode *temp = list->getHead();
        for (int i = 0; i < n; i++) {
            bool cur = (temp == list->getCurrent());
            QColor col = temp->symbol == 'X' ? CYAN : MAGENTA;
            QRectF box(pos[i].x() - 44, pos[i].y() - 24, 88, 48);
            if (cur) drawGlowRect(p, box, 12, col, 2);
            p.setPen(QPen(cur ? col : QColor(70, 64, 120), 2));
            p.setBrush(QColor(16, 14, 36));
            p.drawRoundedRect(box, 12, 12);
            QFont f;
            f.setPixelSize(20);
            f.setBold(true);
            p.setFont(f);
            p.setPen(col);
            p.drawText(QRectF(box.left(), box.top() + 2, box.width(), 26), Qt::AlignCenter, QString(QChar(temp->symbol)));
            f.setPixelSize(10);
            f.setBold(false);
            p.setFont(f);
            p.setPen(TEXT);
            QString nm = QString::fromStdString(temp->playerName);
            if (nm.length() > 12) nm = nm.left(11) + ".";
            p.drawText(QRectF(box.left(), box.top() + 26, box.width(), 18), Qt::AlignCenter, nm);
            bool leftSide = pos[i].x() < centre.x();
            int align = (leftSide ? Qt::AlignLeft : Qt::AlignRight) | Qt::AlignVCenter;
            f.setPixelSize(11);
            f.setBold(true);
            p.setFont(f);
            if (temp == list->getHead()) {
                p.setPen(MUTED);
                p.drawText(QRectF(box.left() + 2, box.top() - 17, box.width() - 4, 14), align, "head");
            }
            if (cur) {
                p.setPen(col);
                p.drawText(QRectF(box.left() + 2, box.bottom() + 3, box.width() - 4, 14), align, "current");
            }
            temp = temp->next;
        }
    }

private:
    TicTacToePage *page;
};

// =====================================================================
TicTacToePage::TicTacToePage(MainWindow *m) : Page(m) {
    for (int i = 0; i < 9; i++) board[i] = ' ';
    started = false;
    gameOver = false;
    replaying = false;
    oStarts = false;
    difficulty = 1;
    winLine[0] = winLine[1] = winLine[2] = -1;
    sessionX = sessionO = sessionDraws = 0;
    aiToken = 0;
    replayStep = replayTotal = 0;

    QVBoxLayout *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 4, 0);
    v->setSpacing(14);
    v->addWidget(makeHeader("Tic-Tac-Toe",
                            "Get three in a row. Play a friend on this computer or challenge the AI.",
                            "<span style='color:#9dff4f'>CIRCULAR LIST</span> turns  -  <span style='color:#ffd23f'>STACK</span> undo  -  <span style='color:#ff9f43'>QUEUE</span> replay",
                            "GAME 02", LIME));

    // setup bar
    QFrame *setup = makeCard();
    QHBoxLayout *sl = new QHBoxLayout(setup);
    sl->setContentsMargins(18, 10, 18, 10);
    sl->setSpacing(10);
    QLabel *xTag = new QLabel("X");
    xTag->setStyleSheet("color:#22e3ff; font-size:24px; font-weight:900;");
    sl->addWidget(xTag);
    xLabel = new QLabel("-");
    xLabel->setStyleSheet("color:#ffffff; font-weight:700;");
    sl->addWidget(xLabel);
    sl->addSpacing(6);
    sl->addWidget(makeLabel("vs", "Muted"));
    sl->addSpacing(6);
    QLabel *oTag = new QLabel("O");
    oTag->setStyleSheet("color:#ff3df2; font-size:24px; font-weight:900;");
    sl->addWidget(oTag);
    opponentBox = new QComboBox;
    opponentBox->setMinimumWidth(210);
    opponentBox->setToolTip("Filled by traversing PlayerList (head -> NULL)");
    sl->addWidget(opponentBox);
    QFrame *seg = makeCard(nullptr, "InnerCard");
    QHBoxLayout *dl = new QHBoxLayout(seg);
    dl->setContentsMargins(3, 3, 3, 3);
    dl->setSpacing(2);
    const char *diffs[3] = { "Easy", "Medium", "Impossible" };
    for (int i = 0; i < 3; i++) {
        diffBtn[i] = makeButton(diffs[i], "seg");
        diffBtn[i]->setCheckable(true);
        diffBtn[i]->setToolTip(i == 2 ? "Minimax search - the AI never loses" : "Computer difficulty");
        dl->addWidget(diffBtn[i]);
        connect(diffBtn[i], &QPushButton::clicked, this, [this, i]() { setDifficulty(i); });
    }
    sl->addWidget(seg);
    sl->addStretch();
    starterLabel = makeLabel("", "Muted");
    sl->addWidget(starterLabel);
    QPushButton *swapBtn = makeButton("Swap starter");
    swapBtn->setToolTip("TurnList::rotateStart()  - head = head->next");
    sl->addWidget(swapBtn);
    QPushButton *startBtn = makeButton("START MATCH", "primary");
    startBtn->setMinimumWidth(140);
    sl->addWidget(startBtn);
    v->addWidget(setup);

    QHBoxLayout *row = new QHBoxLayout;
    row->setSpacing(16);
    QFrame *bcard = makeCard();
    QVBoxLayout *bl = new QVBoxLayout(bcard);
    bl->setContentsMargins(12, 12, 12, 10);
    boardView = new TttBoard(this);
    bl->addWidget(boardView, 1);
    status = new QLabel;
    status->setAlignment(Qt::AlignCenter);
    status->setMinimumHeight(30);
    bl->addWidget(status);
    row->addWidget(bcard, 1);

    QFrame *panel = makeCard();
    panel->setFixedWidth(330);
    QVBoxLayout *pl = new QVBoxLayout(panel);
    pl->setContentsMargins(16, 14, 16, 14);
    pl->setSpacing(8);
    pl->addWidget(makeLabel("TURN RING  (CIRCULAR LIST)", "Section"));
    ring = new TurnRing(this);
    pl->addWidget(ring);
    QHBoxLayout *b2 = new QHBoxLayout;
    undoBtn = makeButton("Undo");
    undoBtn->setToolTip("MoveStack::pop()  + MoveQueue::removeLast()  + TurnList::previousTurn()");
    replayBtn = makeButton("Replay");
    replayBtn->setToolTip("MoveQueue: dequeue each move in play order (FIFO)");
    QPushButton *howBtn = makeButton("?");
    howBtn->setFixedWidth(44);
    b2->addWidget(undoBtn);
    b2->addWidget(replayBtn);
    b2->addWidget(howBtn);
    pl->addLayout(b2);
    pl->addWidget(makeLabel("THIS SESSION", "Section"));
    QHBoxLayout *sc = new QHBoxLayout;
    auto scoreBox = [&](const QString &t, QLabel *&out, QColor c) {
        QFrame *f = makeCard(nullptr, "InnerCard");
        QVBoxLayout *fl = new QVBoxLayout(f);
        fl->setContentsMargins(8, 6, 8, 6);
        fl->setSpacing(0);
        QLabel *tl = makeLabel(t, "Section");
        tl->setAlignment(Qt::AlignCenter);
        fl->addWidget(tl);
        out = new QLabel("0");
        out->setAlignment(Qt::AlignCenter);
        out->setStyleSheet(QString("font-size:24px; font-weight:900; color:%1;").arg(c.name()));
        fl->addWidget(out);
        sc->addWidget(f);
    };
    scoreBox("X WINS", scoreX, CYAN);
    scoreBox("O WINS", scoreO, MAGENTA);
    scoreBox("DRAWS", scoreD, MUTED);
    pl->addLayout(sc);
    pl->addStretch();
    QPushButton *dsBtn = makeButton("View turn ring in DS Inspector");
    connect(dsBtn, &QPushButton::clicked, this, [this]() { main->openInspector(DS_CIRCULAR); });
    pl->addWidget(dsBtn);
    row->addWidget(panel);
    v->addLayout(row, 1);

    replayTimer = new QTimer(this);
    connect(replayTimer, &QTimer::timeout, this, [this]() {
        // dequeue the next move, show it, then enqueue it again (queue is kept)
        int value = moveLog.dequeue();
        moveLog.enqueue(value);
        int c = value % 100;
        char sym = (value / 100 == 1) ? 'X' : 'O';
        board[c] = sym;
        boardView->markPlaced(c);
        replayStep++;
        status->setText(QString("Replay %1/%2:  %3 -> cell %4").arg(replayStep).arg(replayTotal).arg(QChar(sym)).arg(c + 1));
        status->setStyleSheet("color:#ff9f43; font-weight:700; font-size:14px;");
        if (replayStep >= replayTotal) {
            replayTimer->stop();
            replaying = false;
            boardView->resetLine();
            updatePanel();
        }
        boardView->update();
    });

    connect(startBtn, &QPushButton::clicked, this, [this]() { startMatch(); });
    connect(undoBtn, &QPushButton::clicked, this, [this]() { doUndo(); });
    connect(replayBtn, &QPushButton::clicked, this, [this]() { doReplay(); });
    connect(swapBtn, &QPushButton::clicked, this, [this]() {
        oStarts = !oStarts;
        if (started && !gameOver && undo.isEmpty()) {          // apply now if no move yet
            turns.rotateStart();
            main->logOp("CIRCULAR", QString("TurnList::rotateStart() -> head = %1").arg(QChar(turns.getHead()->symbol)));
            aiToken++;
            if (isComputerTurn()) {
                int token = aiToken;
                QTimer::singleShot(500, this, [this, token]() { if (token == aiToken) computerMove(); });
            }
        } else if (started && !gameOver) {
            main->toast("Starter change applies to the next match", TOAST_INFO);
        }
        updatePanel();
    });
    connect(opponentBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        bool vsAi = opponentBox->currentData().toInt() == COMPUTER_ID;
        for (int i = 0; i < 3; i++) diffBtn[i]->setEnabled(vsAi);
    });
    connect(howBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(this, "How to play - Tic-Tac-Toe",
            "Take turns placing X and O. Three in a row (row, column or diagonal) wins.\n\n"
            "Turns come from a CIRCULAR linked list: after O, current->next is X again.\n"
            "Undo pops the last move from a STACK.\n"
            "Replay dequeues every move from a QUEUE in the order it was played.\n\n"
            "Computer levels: Easy (random), Medium (win / block), Impossible (minimax search).\n"
            "Against the computer, Undo takes back both your move and the computer's.");
    });
    setDifficulty(1);
    updatePanel();
}

void TicTacToePage::setDifficulty(int d) {
    difficulty = d;
    for (int i = 0; i < 3; i++) diffBtn[i]->setChecked(i == d);
}

void TicTacToePage::refresh() {
    if (main->currentUser == NULL) return;
    xLabel->setText(QString::fromStdString(main->currentUser->name));

    // fill the opponent list by traversing the singly linked list
    int keep = opponentBox->currentIndex() >= 0 ? opponentBox->currentData().toInt() : COMPUTER_ID;
    opponentBox->blockSignals(true);
    opponentBox->clear();
    opponentBox->addItem("Computer (AI)", COMPUTER_ID);
    opponentBox->addItem("Guest player", GUEST_ID);
    PlayerNode *temp = main->players.getHead();
    while (temp != NULL) {
        if (temp != main->currentUser)
            opponentBox->addItem(QString("%1  (ID %2)").arg(QString::fromStdString(temp->name)).arg(temp->id), temp->id);
        temp = temp->next;
    }
    opponentBox->blockSignals(false);
    int idx = opponentBox->findData(keep);
    opponentBox->setCurrentIndex(idx >= 0 ? idx : 0);
    bool vsAi = opponentBox->currentData().toInt() == COMPUTER_ID;
    for (int i = 0; i < 3; i++) diffBtn[i]->setEnabled(vsAi);
    updatePanel();
}

void TicTacToePage::leave() {
    if (replaying) {
        replayTimer->stop();
        replaying = false;
    }
}

bool TicTacToePage::isComputerTurn() {
    TurnNode *c = turns.getCurrent();
    return c != NULL && c->playerId == COMPUTER_ID;
}

void TicTacToePage::startMatch() {
    if (main->currentUser == NULL) return;
    replayTimer->stop();
    replaying = false;
    aiToken++;

    int oppId = opponentBox->currentData().toInt();
    QString oppName = "Computer";
    if (oppId == COMPUTER_ID) {
        const char *lv[3] = { "Computer (Easy)", "Computer (Medium)", "Computer (Impossible)" };
        oppName = lv[difficulty];
    }
    if (oppId == GUEST_ID) oppName = "Guest";
    if (oppId > 0) {
        PlayerNode *p = main->players.searchById(oppId);
        if (p == NULL) {
            main->toast("That player no longer exists", TOAST_ERROR);
            refresh();
            return;
        }
        oppName = QString::fromStdString(p->name);
    }

    // build the circular list: X -> O -> back to X
    turns.clearAll();
    turns.addPlayer('X', main->currentUser->name, main->currentUser->id);
    turns.addPlayer('O', oppName.toStdString(), oppId);
    main->logOp("CIRCULAR", QString("TurnList::addPlayer('X', \"%1\")  addPlayer('O', \"%2\")  -> O->next = X")
                                .arg(QString::fromStdString(main->currentUser->name)).arg(oppName));
    if (oStarts) {
        turns.rotateStart();
        main->logOp("CIRCULAR", "TurnList::rotateStart() -> O starts");
    }
    for (int i = 0; i < 9; i++) board[i] = ' ';
    undo.clear();
    moveLog.clear();
    winLine[0] = winLine[1] = winLine[2] = -1;
    started = true;
    gameOver = false;
    boardView->particles.clear();
    updatePanel();
    boardView->update();
    if (isComputerTurn()) {
        int token = aiToken;
        QTimer::singleShot(600, this, [this, token]() { if (token == aiToken) computerMove(); });
    }
}

void TicTacToePage::cellClicked(int c) {
    if (!started) {
        main->toast("Press START MATCH first", TOAST_INFO);
        return;
    }
    if (replaying) return;
    if (gameOver) {
        main->toast("Match over - press START MATCH to play again", TOAST_INFO);
        return;
    }
    if (isComputerTurn()) return;           // wait for the computer
    if (board[c] != ' ') {
        status->setText(QString("Cell %1 is already taken.").arg(c + 1));
        status->setStyleSheet("color:#ff8fa3; font-weight:700; font-size:14px;");
        return;
    }
    makeMove(c);
}

void TicTacToePage::makeMove(int c) {
    char sym = turns.getCurrent()->symbol;
    board[c] = sym;
    boardView->markPlaced(c);
    undo.push(c, sym);
    moveLog.enqueue((sym == 'X' ? 100 : 200) + c);
    main->logOp("STACK", QString("undo.push(cell %1, '%2')").arg(c + 1).arg(QChar(sym)));
    main->logOp("QUEUE", QString("moveLog.enqueue(%1 -> cell %2)   size = %3").arg(QChar(sym)).arg(c + 1).arg(moveLog.size()));

    char winner = findWinner();
    bool full = true;
    for (int i = 0; i < 9; i++)
        if (board[i] == ' ') full = false;
    if (winner != ' ' || full) {
        finishGame(winner);
        return;
    }
    turns.nextTurn();
    main->logOp("CIRCULAR", QString("TurnList::nextTurn() -> current = current->next = '%1'").arg(QChar(turns.getCurrent()->symbol)));
    updatePanel();
    boardView->update();
    if (isComputerTurn()) {
        int token = aiToken;
        QTimer::singleShot(550, this, [this, token]() { if (token == aiToken) computerMove(); });
    }
}

void TicTacToePage::computerMove() {
    if (!started || gameOver || !isComputerTurn()) return;
    int c = bestMove(turns.getCurrent()->symbol);
    if (c >= 0) makeMove(c);
}

char TicTacToePage::winnerOf(const char b[]) {
    for (int l = 0; l < 8; l++) {
        char a = b[LINES[l][0]];
        if (a != ' ' && a == b[LINES[l][1]] && a == b[LINES[l][2]]) return a;
    }
    return ' ';
}

// MINIMAX: try every free cell, assume both sides play perfectly.
// +10 = "me" wins, -10 = the other side wins, 0 = draw (depth prefers faster wins)
int TicTacToePage::minimax(char me, char turn, int depth) {
    char w = winnerOf(board);
    if (w == me) return 10 - depth;
    if (w != ' ') return depth - 10;
    bool full = true;
    for (int i = 0; i < 9; i++) if (board[i] == ' ') full = false;
    if (full) return 0;

    char next = (turn == 'X') ? 'O' : 'X';
    int best = (turn == me) ? -100 : 100;
    for (int i = 0; i < 9; i++) {
        if (board[i] != ' ') continue;
        board[i] = turn;                       // try the move
        int score = minimax(me, next, depth + 1);
        board[i] = ' ';                        // take it back
        if (turn == me) best = qMax(best, score);
        else best = qMin(best, score);
    }
    return best;
}

// Easy: random (sometimes blocks).  Medium: win -> block -> centre -> corner.  Impossible: minimax.
int TicTacToePage::bestMove(char me) {
    int freeCells[9], nf = 0;
    for (int i = 0; i < 9; i++)
        if (board[i] == ' ') freeCells[nf++] = i;
    if (nf == 0) return -1;

    if (difficulty == 2) {
        int bestScore = -1000, bestCell = freeCells[0];
        char other = (me == 'X') ? 'O' : 'X';
        for (int k = 0; k < nf; k++) {
            board[freeCells[k]] = me;
            int s = minimax(me, other, 1);
            board[freeCells[k]] = ' ';
            if (s > bestScore) { bestScore = s; bestCell = freeCells[k]; }
        }
        return bestCell;
    }

    char other = (me == 'X') ? 'O' : 'X';
    char who[2] = { me, other };
    int checks = (difficulty == 0) ? (QRandomGenerator::global()->bounded(3) == 0 ? 2 : 0) : 2;
    for (int w = 0; w < checks; w++) {
        for (int l = 0; l < 8; l++) {
            int count = 0, empty = -1;
            for (int k = 0; k < 3; k++) {
                if (board[LINES[l][k]] == who[w]) count++;
                else if (board[LINES[l][k]] == ' ') empty = LINES[l][k];
            }
            if (count == 2 && empty >= 0) return empty;
        }
    }
    if (difficulty == 0) return freeCells[QRandomGenerator::global()->bounded(nf)];
    if (board[4] == ' ') return 4;
    int corners[4] = { 0, 2, 6, 8 };
    int freeCorners[4], nc = 0;
    for (int i = 0; i < 4; i++)
        if (board[corners[i]] == ' ') freeCorners[nc++] = corners[i];
    if (nc > 0) return freeCorners[QRandomGenerator::global()->bounded(nc)];
    return freeCells[0];
}

char TicTacToePage::findWinner() {
    for (int l = 0; l < 8; l++) {
        char a = board[LINES[l][0]];
        if (a != ' ' && a == board[LINES[l][1]] && a == board[LINES[l][2]]) {
            for (int k = 0; k < 3; k++) winLine[k] = LINES[l][k];
            return a;
        }
    }
    return ' ';
}

void TicTacToePage::finishGame(char winner) {
    gameOver = true;
    boardView->resetLine();
    QString result;
    if (winner == ' ') {
        sessionDraws++;
        result = "Draw";
        main->toast("It's a draw!", TOAST_INFO);
    } else {
        TurnNode *w = turns.searchBySymbol(winner);
        result = QString::fromStdString(w->playerName) + " won";
        if (winner == 'X') sessionX++;
        else sessionO++;
        if (w->playerId > 0) {
            PlayerNode *p = main->players.searchById(w->playerId);
            if (p != NULL) {
                p->tttWins++;
                main->logOp("SINGLY", QString("searchById(%1)->tttWins++").arg(p->id));
            }
        }
        QColor col = winner == 'X' ? CYAN : MAGENTA;
        for (int k = 0; k < 3; k++)
            boardView->particles.burst(boardView->cellCentre(winLine[k]), col, 30, 5);
        if (w->playerId != COMPUTER_ID)
            QTimer::singleShot(250, boardView, [this]() {
                boardView->particles.confetti(QRectF(0, 0, boardView->width(), boardView->height()), 160);
            });
        main->toast(result + "!", w->playerId == COMPUTER_ID ? TOAST_ERROR : TOAST_SUCCESS);
    }
    // games played for every registered player in the ring (do-while over the circle)
    TurnNode *temp = turns.getHead();
    do {
        if (temp->playerId > 0) {
            PlayerNode *p = main->players.searchById(temp->playerId);
            if (p != NULL) p->gamesPlayed++;
        }
        temp = temp->next;
    } while (temp != turns.getHead());

    main->gameFinished("Tic-Tac-Toe");
    updatePanel();
    boardView->update();
}

void TicTacToePage::undoOne() {
    int c, sym;
    if (!undo.pop(c, sym)) return;
    board[c] = ' ';
    moveLog.removeLast();
    turns.previousTurn();
    main->logOp("STACK", QString("undo.pop() = (cell %1, '%2')").arg(c + 1).arg(QChar(char(sym))));
    main->logOp("QUEUE", QString("moveLog.removeLast()  (rotate size-1 times, then dequeue)  size = %1").arg(moveLog.size()));
    main->logOp("CIRCULAR", QString("TurnList::previousTurn() -> current = '%1'").arg(QChar(turns.getCurrent()->symbol)));
}

void TicTacToePage::doUndo() {
    if (!started || gameOver || replaying) return;
    if (undo.isEmpty()) {
        main->toast("Nothing to undo (stack is empty)", TOAST_ERROR);
        return;
    }
    aiToken++;                                   // cancel a pending computer move
    undoOne();
    if (isComputerTurn() && !undo.isEmpty())     // vs computer: take back its move too
        undoOne();
    updatePanel();
    boardView->update();
    if (isComputerTurn()) {
        int token = aiToken;
        QTimer::singleShot(600, this, [this, token]() { if (token == aiToken) computerMove(); });
    }
}

void TicTacToePage::doReplay() {
    if (!gameOver || moveLog.isEmpty() || replaying) return;
    for (int i = 0; i < 9; i++) board[i] = ' ';
    replaying = true;
    replayStep = 0;
    replayTotal = moveLog.size();
    boardView->particles.clear();
    main->logOp("QUEUE", QString("replay: %1 x dequeue() then enqueue() (FIFO order kept)").arg(replayTotal));
    updatePanel();
    boardView->update();
    replayTimer->start(650);
}

void TicTacToePage::updatePanel() {
    starterLabel->setText(oStarts ? "O plays first" : "X plays first");
    scoreX->setText(QString::number(sessionX));
    scoreO->setText(QString::number(sessionO));
    scoreD->setText(QString::number(sessionDraws));
    undoBtn->setEnabled(started && !gameOver && !replaying && !undo.isEmpty());
    replayBtn->setEnabled(gameOver && !replaying && !moveLog.isEmpty());

    if (!replaying) {
        QString text, color = "#eceaff";
        if (!started) {
            text = "Choose an opponent and press START MATCH.";
            color = "#928dbe";
        } else if (gameOver) {
            char w = winLine[0] >= 0 ? board[winLine[0]] : ' ';
            if (w == ' ') text = "Draw! Press Replay to watch it again, or START MATCH.";
            else text = QString("%1 wins!  Press Replay to watch the match.")
                            .arg(QString::fromStdString(turns.searchBySymbol(w)->playerName));
            color = "#9dff4f";
        } else {
            TurnNode *c = turns.getCurrent();
            text = QString("%1's turn  (%2)").arg(QString::fromStdString(c->playerName)).arg(QChar(c->symbol));
            if (c->playerId == COMPUTER_ID) text = "Computer is thinking...";
            color = c->symbol == 'X' ? "#22e3ff" : "#ff3df2";
        }
        status->setText(text);
        status->setStyleSheet(QString("color:%1; font-weight:700; font-size:14px;").arg(color));
    }

    ring->update();
}
