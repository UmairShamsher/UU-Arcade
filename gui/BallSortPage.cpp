#include "BallSortPage.h"
#include "MainWindow.h"
#include "DSViewPage.h"
#include "Effects.h"

#include <QGridLayout>
#include <QKeyEvent>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QVariantAnimation>

using namespace Theme;

static const char *COLOUR_NAMES[7] = { "Red", "Cyan", "Lime", "Yellow", "Violet", "Orange", "Pink" };

// ---------------------------------------------------------------------
//  The board only DRAWS the stacks, animates and reports clicks.
//  All game rules are in BallSortPage.
// ---------------------------------------------------------------------
class BallSortBoard : public QWidget {
public:
    explicit BallSortBoard(BallSortPage *p) : page(p) {
        setMinimumSize(520, 380);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
        timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() {
            if (!isVisible()) return;
            phase += 0.05;
            particles.update(0.016);
            update();
        });
        timer->start(16);
        fly = new QVariantAnimation(this);
        fly->setDuration(300);
        fly->setEasingCurve(QEasingCurve::InOutQuad);
        connect(fly, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) { flyT = v.toDouble(); });
        connect(fly, &QVariantAnimation::finished, this, [this]() {
            flyTo = -1;
            if (pendingBurst >= 0) {             // a tube was completed by this move
                QRectF r = tubeRect(pendingBurst);
                particles.burst(QPointF(r.center().x(), r.top() + 20), burstColor, 46, 5.0);
                pendingBurst = -1;
            }
        });
    }

    ParticleSystem particles;

    // start the flying-ball animation (the data has already moved)
    void animateMove(int from, int to, int colour, bool completesTube) {
        fly->stop();
        flyFrom = from;
        flyTo = to;
        flyColour = colour;
        flyT = 0;
        pendingBurst = completesTube ? to : -1;
        burstColor = ballColor(colour);
        fly->setStartValue(0.0);
        fly->setEndValue(1.0);
        fly->start();
    }

    void celebrate() { particles.confetti(QRectF(0, 0, width(), height()), 220); }

    QRectF tubeRect(int i) {
        int n = page->tubeCount();
        double tubeW = 66 * scale(), gap = 30 * scale();
        double tubeH = tubeHeight();
        double total = n * tubeW + (n - 1) * gap;
        double x0 = (width() - total) / 2.0;
        double y0 = (height() - tubeH) / 2.0 + 34;
        return QRectF(x0 + i * (tubeW + gap), y0, tubeW, tubeH);
    }

protected:
    void keyPressEvent(QKeyEvent *e) override { page->keyPressed(e->key()); }

    void mousePressEvent(QMouseEvent *e) override {
        setFocus();
        QPointF pos = eventPos(e);
        for (int i = 0; i < page->tubeCount(); i++) {
            if (tubeRect(i).adjusted(-12, -70, 12, 24).contains(pos)) {
                page->tubeClicked(i);
                return;
            }
        }
    }

    QPointF ballPos(int tube, int index) {
        QRectF r = tubeRect(tube);
        double s = scale();
        double ballD = 48 * s, gapB = 7 * s;
        return QPointF(r.center().x(), r.bottom() - 8 * s - ballD / 2 - index * (ballD + gapB));
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        int n = page->tubeCount();
        double s = scale();
        double ballD = 48 * s;

        // floor glow
        QRectF first = tubeRect(0), last = tubeRect(n - 1);
        double fw = (last.right() - first.left()) / 1.5;
        QRadialGradient floor(QPointF(width() / 2.0, first.bottom() + 16), fw);
        floor.setColorAt(0, QColor(139, 92, 246, 60));
        floor.setColorAt(1, QColor(139, 92, 246, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(floor);
        p.drawEllipse(QPointF(width() / 2.0, first.bottom() + 16), fw, 46);

        for (int i = 0; i < n; i++) {
            TubeStack *t = page->tube(i);
            QRectF r = tubeRect(i);
            bool sel = (page->selectedTube() == i);
            bool done = t->isFull() && t->isSolved();

            QColor border(150, 140, 230, 140);
            if (done) border = ballColor(t->peek());
            if (sel) border = CYAN;
            if (sel || done) drawGlowRect(p, r, r.width() / 2, border, 2.2);
            QLinearGradient glass(r.topLeft(), r.topRight());
            glass.setColorAt(0, QColor(255, 255, 255, 34));
            glass.setColorAt(0.3, QColor(255, 255, 255, 8));
            glass.setColorAt(0.8, QColor(255, 255, 255, 4));
            glass.setColorAt(1, QColor(255, 255, 255, 26));
            p.setPen(QPen(border, 2.2));
            p.setBrush(glass);
            p.drawRoundedRect(r, r.width() / 2, r.width() / 2);
            p.setPen(QPen(border, 3, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(r.left() - 6, r.top() + 2), QPointF(r.right() + 6, r.top() + 2));
            // glass highlight stripe
            p.setPen(QPen(QColor(255, 255, 255, 40), 3, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(r.left() + 9 * s, r.top() + 18), QPointF(r.left() + 9 * s, r.bottom() - r.width() / 2));

            int count = t->size();
            for (int b = 0; b < count; b++) {
                if (flyTo == i && b == count - 1) continue;      // this ball is still flying
                QPointF c = ballPos(i, b);
                if (sel && b == count - 1)
                    c.setY(r.top() - ballD / 2 - 16 * s + qSin(phase * 3) * 4);
                drawBall(p, c, ballD / 2, ballColor(t->getAt(b)));
            }

            QFont f;
            f.setPixelSize(qMax(10, int(12 * s)));
            f.setBold(true);
            p.setFont(f);
            p.setPen(sel ? CYAN : (done ? border : MUTED));
            p.drawText(QRectF(r.left() - 20, r.bottom() + 8, r.width() + 40, 18), Qt::AlignCenter,
                       done ? QString("T%1  OK").arg(i + 1) : QString("T%1").arg(i + 1));
            f.setBold(false);
            f.setPixelSize(qMax(9, int(11 * s)));
            p.setFont(f);
            p.setPen(QColor(111, 106, 158));
            p.drawText(QRectF(r.left() - 20, r.bottom() + 25, r.width() + 40, 16), Qt::AlignCenter,
                       QString("top=%1").arg(t->size() - 1));
        }

        // flying ball: up out of the source, across, down into the target
        if (flyTo >= 0) {
            QRectF a = tubeRect(flyFrom), b = tubeRect(flyTo);
            double lift = qMin(a.top(), b.top()) - ballD / 2 - 22 * s;
            QPointF start(a.center().x(), a.top() - ballD / 2 - 16 * s);
            QPointF end = ballPos(flyTo, page->tube(flyTo)->size() - 1);
            QPointF c;
            if (flyT < 0.3) {
                double t = flyT / 0.3;
                c = QPointF(start.x(), start.y() + (lift - start.y()) * t);
            } else if (flyT < 0.7) {
                double t = (flyT - 0.3) / 0.4;
                c = QPointF(start.x() + (end.x() - start.x()) * t, lift - qSin(t * PI) * 26 * s);
            } else {
                double t = (flyT - 0.7) / 0.3;
                c = QPointF(end.x(), lift + (end.y() - lift) * t);
            }
            drawBall(p, c, ballD / 2, ballColor(flyColour));
        }

        // solved banner
        if (page->isSolved()) {
            QRectF b(width() / 2.0 - 240, 12, 480, 66);
            QLinearGradient g(b.topLeft(), b.topRight());
            g.setColorAt(0, QColor(157, 255, 79, 70));
            g.setColorAt(1, QColor(34, 227, 255, 70));
            drawGlowRect(p, b, 18, LIME, 2);
            p.setPen(Qt::NoPen);
            p.setBrush(g);
            p.drawRoundedRect(b, 18, 18);
            QFont f;
            f.setPixelSize(26);
            f.setBold(true);
            p.setFont(f);
            drawGlowText(p, b, Qt::AlignCenter, QString("PUZZLE SOLVED!  +%1").arg(page->lastScore()), Qt::white);
        }
        particles.draw(p);
    }

private:
    double scale() {
        int n = page->tubeCount();
        double needW = n * 66 + (n - 1) * 30 + 40;
        double needH = 4 * (48 + 7) + 30 + 200;
        double s = qMin(width() / needW, height() / needH);
        return qBound(0.55, s, 1.25);
    }
    double tubeHeight() { return (4 * (48 + 7) + 22) * scale(); }

    BallSortPage *page;
    QTimer *timer;
    QVariantAnimation *fly;
    double phase = 0;
    int flyFrom = -1, flyTo = -1, flyColour = 0;
    double flyT = 0;
    int pendingBurst = -1;
    QColor burstColor;
};

// =====================================================================
BallSortPage::BallSortPage(MainWindow *m) : Page(m) {
    for (int i = 0; i < MAX_TUBES; i++)
        tube_[i] = new TubeStack(TUBE_CAPACITY);
    tubes = 5;
    colours = 3;
    level = 0;
    selected = -1;
    moves = 0;
    undos = 0;
    solved = false;
    score = 0;
    started = false;
    finalSeconds = 0;

    QVBoxLayout *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 4, 0);
    v->setSpacing(14);
    v->addWidget(makeHeader("Ball Sort Puzzle",
                            "Click a tube to lift its top ball, then click where to drop it.  Keys: 1-9, Z undo, Y redo.",
                            "<span style='color:#ffd23f'>ARRAY STACK</span> per tube  -  <span style='color:#ffd23f'>UNDO + REDO</span> linked stacks",
                            "GAME 01", YELLOW));

    QHBoxLayout *row = new QHBoxLayout;
    row->setSpacing(16);

    QFrame *bcard = makeCard();
    QVBoxLayout *bl = new QVBoxLayout(bcard);
    bl->setContentsMargins(12, 12, 12, 10);
    board = new BallSortBoard(this);
    bl->addWidget(board, 1);
    status = new QLabel;
    status->setAlignment(Qt::AlignCenter);
    status->setMinimumHeight(30);
    bl->addWidget(status);
    row->addWidget(bcard, 1);

    // side panel
    QFrame *panel = makeCard();
    panel->setFixedWidth(300);
    QVBoxLayout *pl = new QVBoxLayout(panel);
    pl->setContentsMargins(16, 16, 16, 16);
    pl->setSpacing(9);
    pl->addWidget(makeLabel("LEVEL", "Section"));
    QFrame *seg = makeCard(nullptr, "InnerCard");
    QHBoxLayout *sl = new QHBoxLayout(seg);
    sl->setContentsMargins(4, 4, 4, 4);
    sl->setSpacing(4);
    const char *levels[3] = { "Easy", "Medium", "Hard" };
    for (int i = 0; i < 3; i++) {
        levelBtn[i] = makeButton(levels[i], "seg");
        levelBtn[i]->setCheckable(true);
        levelBtn[i]->setFocusPolicy(Qt::NoFocus);
        sl->addWidget(levelBtn[i]);
        connect(levelBtn[i], &QPushButton::clicked, this, [this, i]() { setLevel(i); });
    }
    pl->addWidget(seg);

    QGridLayout *grid = new QGridLayout;
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(8);
    auto statBox = [&](int r, int c, const QString &title, QLabel *&valueOut, QColor col) {
        QFrame *f = makeCard(nullptr, "InnerCard");
        QVBoxLayout *fl = new QVBoxLayout(f);
        fl->setContentsMargins(10, 7, 10, 7);
        fl->setSpacing(0);
        fl->addWidget(makeLabel(title, "Section"));
        valueOut = new QLabel("0");
        valueOut->setStyleSheet(QString("font-size:22px; font-weight:800; color:%1;").arg(col.name()));
        fl->addWidget(valueOut);
        grid->addWidget(f, r, c);
    };
    statBox(0, 0, "MOVES", movesLabel, CYAN);
    statBox(0, 1, "TIME", timeLabel, PURPLE);
    statBox(1, 0, "TUBES DONE", solvedLabel, LIME);
    statBox(1, 1, "SCORE", scoreLabel, MAGENTA);
    pl->addLayout(grid);
    bestLabel = makeLabel("", "Muted");
    pl->addWidget(bestLabel);

    QPushButton *newBtn = makeButton("New Puzzle", "primary");
    newBtn->setMinimumHeight(42);
    newBtn->setFocusPolicy(Qt::NoFocus);
    pl->addWidget(newBtn);
    QHBoxLayout *b2 = new QHBoxLayout;
    undoBtn = makeButton("Undo");
    undoBtn->setToolTip("undo.pop(from, to) -> move the ball back -> redo.push(from, to)");
    redoBtn = makeButton("Redo");
    redoBtn->setToolTip("redo.pop(from, to) -> move again -> undo.push(from, to)");
    QPushButton *restartBtn = makeButton("Restart");
    QPushButton *howBtn = makeButton("?");
    howBtn->setFixedWidth(40);
    undoBtn->setFocusPolicy(Qt::NoFocus);
    redoBtn->setFocusPolicy(Qt::NoFocus);
    restartBtn->setFocusPolicy(Qt::NoFocus);
    howBtn->setFocusPolicy(Qt::NoFocus);
    b2->addWidget(undoBtn);
    b2->addWidget(redoBtn);
    pl->addLayout(b2);
    QHBoxLayout *b3 = new QHBoxLayout;
    b3->addWidget(restartBtn);
    b3->addWidget(howBtn);
    pl->addLayout(b3);

    pl->addStretch();
    QPushButton *dsBtn = makeButton("View stacks in DS Inspector");
    dsBtn->setFocusPolicy(Qt::NoFocus);
    connect(dsBtn, &QPushButton::clicked, this, [this]() { main->openInspector(DS_STACKS); });
    pl->addWidget(dsBtn);
    row->addWidget(panel);
    v->addLayout(row, 1);

    secondTimer = new QTimer(this);
    connect(secondTimer, &QTimer::timeout, this, [this]() { updatePanel(); });

    connect(newBtn, &QPushButton::clicked, this, [this]() { newPuzzle(); board->setFocus(); });
    connect(restartBtn, &QPushButton::clicked, this, [this]() { restart(); board->setFocus(); });
    connect(undoBtn, &QPushButton::clicked, this, [this]() { doUndo(); board->setFocus(); });
    connect(redoBtn, &QPushButton::clicked, this, [this]() { doRedo(); board->setFocus(); });
    connect(howBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(this, "How to play - Ball Sort",
            "Goal: every tube must hold balls of ONE colour only.\n\n"
            "1. Click a tube (or press its number 1-9) to lift its top ball - only the top ball can move: a stack!\n"
            "2. Click another tube to drop it there.\n"
            "3. A ball can be dropped only if that tube is not full AND it is empty or its top ball has the same colour.\n"
            "4. Undo (Z) pops your last move from the undo stack and pushes it on the redo stack.\n"
            "    Redo (Y) does the opposite. A new move clears the redo stack.\n\n"
            "Fewer moves and fewer undos = higher score.");
    });

    setLevel(0);
}

BallSortPage::~BallSortPage() {
    for (int i = 0; i < MAX_TUBES; i++)
        delete tube_[i];
}

void BallSortPage::refresh() {
    updatePanel();
    board->update();
    board->setFocus();
    secondTimer->start(1000);
}

void BallSortPage::leave() {
    secondTimer->stop();
}

void BallSortPage::setLevel(int lv) {
    level = lv;
    for (int i = 0; i < 3; i++) levelBtn[i]->setChecked(i == lv);
    newPuzzle();
}

void BallSortPage::setStatus(const QString &text, QColor color) {
    status->setText(text);
    status->setStyleSheet(QString("color:%1; font-weight:700; font-size:14px;").arg(color.name()));
}

void BallSortPage::keyPressed(int key) {
    if (key >= Qt::Key_1 && key <= Qt::Key_9) {
        int t = key - Qt::Key_1;
        if (t < tubes) tubeClicked(t);
    }
    if (key == Qt::Key_Z) doUndo();
    if (key == Qt::Key_Y) doRedo();
    if (key == Qt::Key_R) restart();
    if (key == Qt::Key_N) newPuzzle();
    if (key == Qt::Key_Escape && selected >= 0) {
        selected = -1;
        setStatus("Cancelled.", MUTED);
        board->update();
    }
}

// Fill the tubes with shuffled balls, keep 2 tubes empty
void BallSortPage::newPuzzle() {
    colours = (level == 0) ? 3 : (level == 1 ? 5 : 7);
    tubes = colours + 2;

    int balls[7 * TUBE_CAPACITY];
    int total = colours * TUBE_CAPACITY;
    bool ok = false;
    for (int attempt = 0; attempt < 100 && !ok; attempt++) {
        for (int i = 0; i < total; i++)
            balls[i] = i / TUBE_CAPACITY;
        for (int i = total - 1; i > 0; i--) {            // shuffle
            int j = QRandomGenerator::global()->bounded(i + 1);
            int t = balls[i];
            balls[i] = balls[j];
            balls[j] = t;
        }
        ok = true;                                       // no tube may start already solved
        for (int t = 0; t < colours; t++) {
            bool same = true;
            for (int k = 1; k < TUBE_CAPACITY; k++)
                if (balls[t * TUBE_CAPACITY + k] != balls[t * TUBE_CAPACITY]) same = false;
            if (same) ok = false;
        }
    }
    for (int t = 0; t < tubes; t++) {
        startCount[t] = (t < colours) ? TUBE_CAPACITY : 0;
        for (int k = 0; k < startCount[t]; k++)
            start[t][k] = balls[t * TUBE_CAPACITY + k];
    }
    main->logOp("STACK", QString("new puzzle: %1 x TubeStack(capacity 4), %2 balls pushed").arg(tubes).arg(total));
    restart();
}

// Back to the starting layout: clear every stack and push the balls again
void BallSortPage::restart() {
    for (int t = 0; t < MAX_TUBES; t++)
        tube_[t]->clear();
    for (int t = 0; t < tubes; t++)
        for (int k = 0; k < startCount[t]; k++)
            tube_[t]->push(start[t][k]);
    undo.clear();
    redo.clear();
    selected = -1;
    moves = 0;
    undos = 0;
    solved = false;
    score = 0;
    started = false;
    finalSeconds = 0;
    board->particles.clear();
    setStatus("Pick a tube to start.", MUTED);
    updatePanel();
    board->update();
}

void BallSortPage::tubeClicked(int index) {
    if (solved) {
        setStatus("Solved! Press New Puzzle to play again.", LIME);
        return;
    }
    if (selected == -1) {                               // first click: choose source
        if (tube_[index]->isEmpty()) {
            setStatus(QString("T%1 is empty - nothing to pick (stack underflow).").arg(index + 1), RED);
            return;
        }
        selected = index;
        setStatus(QString("Picked %1 from T%2 (peek). Now choose where to drop it.")
                      .arg(COLOUR_NAMES[tube_[index]->peek()]).arg(index + 1), CYAN);
    } else if (selected == index) {                     // same tube: cancel
        selected = -1;
        setStatus("Cancelled.", MUTED);
    } else {
        int from = selected;
        selected = -1;
        tryMove(from, index);
    }
    board->update();
}

// pop from one stack, push onto the other, then animate it
void BallSortPage::moveBall(int from, int to) {
    int ball = tube_[from]->pop();
    tube_[to]->push(ball);
    bool completes = tube_[to]->isFull() && tube_[to]->isSolved();
    board->animateMove(from, to, ball, completes);
}

// RULE: target not full AND (target empty OR same colour on top)
bool BallSortPage::tryMove(int from, int to) {
    TubeStack *src = tube_[from];
    TubeStack *dst = tube_[to];
    if (dst->isFull()) {
        setStatus(QString("T%1 is full - pushing would overflow the stack!").arg(to + 1), RED);
        main->logOp("STACK", QString("T%1.isFull() == true -> move refused (overflow)").arg(to + 1), false);
        return false;
    }
    if (!dst->isEmpty() && dst->peek() != src->peek()) {
        setStatus(QString("Colours don't match: T%1 has %2 on top.").arg(to + 1).arg(COLOUR_NAMES[dst->peek()]), RED);
        main->logOp("STACK", QString("T%1.peek() = %2 != %3 -> move refused")
                                 .arg(to + 1).arg(COLOUR_NAMES[dst->peek()]).arg(COLOUR_NAMES[src->peek()]), false);
        return false;
    }
    if (!started) {
        started = true;
        clock.start();
    }
    int colour = src->peek();
    moveBall(from, to);
    undo.push(from, to);
    bool hadRedo = !redo.isEmpty();
    redo.clear();                                       // a new move kills the redo history
    moves++;
    main->logOp("STACK", QString("T%1.pop() = %2  ->  T%3.push(%2)   undo.push(%1, %3)%4")
                             .arg(from + 1).arg(COLOUR_NAMES[colour]).arg(to + 1)
                             .arg(hadRedo ? "   redo.clear()" : ""));
    setStatus(QString("Moved %1: T%2 -> T%3").arg(COLOUR_NAMES[colour]).arg(from + 1).arg(to + 1), TEXT);
    checkWin();
    updatePanel();
    return true;
}

// UNDO: pop the last move, move the ball back, remember it for Redo
void BallSortPage::doUndo() {
    if (solved) return;
    int from, to;
    if (!undo.pop(from, to)) {
        setStatus("Nothing to undo - the undo stack is empty.", RED);
        main->logOp("STACK", "undo.pop() -> underflow (empty)", false);
        return;
    }
    moveBall(to, from);
    redo.push(from, to);
    moves--;
    undos++;
    selected = -1;
    main->logOp("STACK", QString("undo.pop() = (T%1, T%2) -> ball back to T%1 -> redo.push(T%1, T%2)").arg(from + 1).arg(to + 1));
    setStatus(QString("Undo: ball back to T%1").arg(from + 1), YELLOW);
    updatePanel();
    board->update();
}

// REDO: pop from the redo stack and make that move again
void BallSortPage::doRedo() {
    if (solved) return;
    int from, to;
    if (!redo.pop(from, to)) {
        setStatus("Nothing to redo - the redo stack is empty.", RED);
        main->logOp("STACK", "redo.pop() -> underflow (empty)", false);
        return;
    }
    moveBall(from, to);
    undo.push(from, to);
    moves++;
    selected = -1;
    main->logOp("STACK", QString("redo.pop() = (T%1, T%2) -> move again -> undo.push(T%1, T%2)").arg(from + 1).arg(to + 1));
    setStatus(QString("Redo: T%1 -> T%2").arg(from + 1).arg(to + 1), YELLOW);
    checkWin();
    updatePanel();
    board->update();
}

void BallSortPage::checkWin() {
    for (int t = 0; t < tubes; t++)
        if (!tube_[t]->isSolved()) return;

    solved = true;
    finalSeconds = started ? int(clock.elapsed() / 1000) : 0;
    score = colours * 200 - moves * 5 - undos * 10 - finalSeconds;
    if (score < 50) score = 50;
    QString levelName = colours == 3 ? "Easy" : (colours == 5 ? "Medium" : "Hard");
    setStatus(QString("Solved in %1 moves and %2 s!  Score %3").arg(moves).arg(finalSeconds).arg(score), LIME);
    QTimer::singleShot(320, board, [this]() { board->celebrate(); });

    PlayerNode *u = main->currentUser;
    if (u != NULL) {
        u->ballSortWins++;
        u->gamesPlayed++;
        bool best = score > u->ballSortBest;
        if (best) u->ballSortBest = score;
        main->logOp("SINGLY", QString("player %1: ballSortWins++, gamesPlayed++%2").arg(u->id).arg(best ? ", new best" : ""));
        main->gameFinished("Ball Sort (" + levelName + ")");
        main->toast(best ? QString("New best score: %1!").arg(score) : QString("Puzzle solved! +%1").arg(score),
                    TOAST_SUCCESS);
    }
}

void BallSortPage::updatePanel() {
    int solvedTubes = 0;
    for (int t = 0; t < tubes; t++)
        if (!tube_[t]->isEmpty() && tube_[t]->isSolved()) solvedTubes++;
    int secs = solved ? finalSeconds : (started ? int(clock.elapsed() / 1000) : 0);
    movesLabel->setText(QString::number(moves));
    timeLabel->setText(QString("%1:%2").arg(secs / 60).arg(secs % 60, 2, 10, QChar('0')));
    solvedLabel->setText(QString("%1/%2").arg(solvedTubes).arg(colours));
    int potential = colours * 200 - moves * 5 - undos * 10 - secs;
    scoreLabel->setText(QString::number(solved ? score : (potential < 50 ? 50 : potential)));
    undoBtn->setEnabled(!undo.isEmpty() && !solved);
    redoBtn->setEnabled(!redo.isEmpty() && !solved);
    if (main->currentUser != NULL)
        bestLabel->setText(QString("Your best Ball Sort score: <b style='color:#ffd23f'>%1</b>").arg(main->currentUser->ballSortBest));
}
