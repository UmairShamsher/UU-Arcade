#include "SnakePage.h"
#include "MainWindow.h"
#include "DSViewPage.h"
#include "Effects.h"

#include <QGridLayout>
#include <QKeyEvent>
#include <QMessageBox>
#include <QRandomGenerator>

using namespace Theme;


// floating "+10" text
struct Popup {
    double x, y, life;
    QString text;
    QColor color;
};

// ---------------------------------------------------------------------
//  Board: draws the grid, the snake (walking the deque) and the food.
//  It has keyboard focus and passes key presses to the page.
// ---------------------------------------------------------------------
class SnakeBoard : public QWidget {
public:
    explicit SnakeBoard(SnakePage *p) : page(p) {
        setMinimumSize(SNAKE_COLS * 17 + 20, SNAKE_ROWS * 17 + 20);
        setFocusPolicy(Qt::StrongFocus);
        timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() {
            if (!isVisible()) return;
            phase += 0.016;
            particles.update(0.016);
            if (shake > 0) shake = qMax(0.0, shake - 0.6);
            int i = 0;
            while (i < popupCount) {
                popups[i].life -= 0.016;
                popups[i].y -= 0.6;
                if (popups[i].life <= 0) popups[i] = popups[--popupCount];
                else i++;
            }
            update();
        });
        timer->start(16);
    }

    ParticleSystem particles;
    double shake = 0;

    QRectF arena() {
        double cell = qMin((width() - 20) / double(SNAKE_COLS), (height() - 20) / double(SNAKE_ROWS));
        double gw = cell * SNAKE_COLS, gh = cell * SNAKE_ROWS;
        return QRectF((width() - gw) / 2, (height() - gh) / 2, gw, gh);
    }
    QPointF cellCentre(int r, int c) {
        QRectF g = arena();
        double cell = g.width() / SNAKE_COLS;
        return QPointF(g.left() + (c + 0.5) * cell, g.top() + (r + 0.5) * cell);
    }
    void popup(int r, int c, const QString &text, QColor col) {
        if (popupCount >= 16) return;
        QPointF pc = cellCentre(r, c);
        popups[popupCount++] = { pc.x(), pc.y() - 10, 0.9, text, col };
    }

protected:
    void keyPressEvent(QKeyEvent *e) override { page->keyInput(e->key()); }
    void mousePressEvent(QMouseEvent *) override { setFocus(); }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        if (shake > 0)
            p.translate((QRandomGenerator::global()->generateDouble() - 0.5) * shake,
                        (QRandomGenerator::global()->generateDouble() - 0.5) * shake);
        QRectF g = arena();
        double cell = g.width() / SNAKE_COLS;
        QColor border = page->portalMode() ? PURPLE : CYAN;

        // arena
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(6, 5, 18, 235));
        p.drawRoundedRect(g.adjusted(-4, -4, 4, 4), 12, 12);
        p.setBrush(QColor(139, 92, 246, 40));
        for (int r = 1; r < SNAKE_ROWS; r++)
            for (int c = 1; c < SNAKE_COLS; c++)
                p.drawEllipse(QPointF(g.left() + c * cell, g.top() + r * cell), 1.1, 1.1);
        QPen bp(border, 2, page->portalMode() ? Qt::DashLine : Qt::SolidLine);
        drawGlowRect(p, g.adjusted(-4, -4, 4, 4), 12, border, 2);
        if (page->portalMode()) {
            p.setPen(bp);
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(g.adjusted(-4, -4, 4, 4), 12, 12);
        }

        // food (pulsing)
        double pulse = 0.5 + 0.5 * qSin(phase * 6);
        QPointF fc = cellCentre(page->foodRow(), page->foodCol());
        QRadialGradient fg(fc, cell * (1.2 + 0.4 * pulse));
        fg.setColorAt(0, QColor(157, 255, 79, 220));
        fg.setColorAt(0.35, QColor(157, 255, 79, 90));
        fg.setColorAt(1, QColor(157, 255, 79, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(fg);
        p.drawEllipse(fc, cell * (1.2 + 0.4 * pulse), cell * (1.2 + 0.4 * pulse));
        p.setBrush(QColor(225, 255, 200));
        p.drawEllipse(fc, cell * 0.24, cell * 0.24);

        // golden bonus with a countdown ring
        if (page->hasBonus()) {
            QPointF bc = cellCentre(page->bonusRow(), page->bonusCol());
            QRadialGradient bg(bc, cell * 1.6);
            bg.setColorAt(0, QColor(255, 210, 63, 230));
            bg.setColorAt(0.4, QColor(255, 210, 63, 90));
            bg.setColorAt(1, QColor(255, 210, 63, 0));
            p.setBrush(bg);
            p.drawEllipse(bc, cell * 1.6, cell * 1.6);
            QPolygonF star;
            for (int k = 0; k < 10; k++) {
                double a = -PI / 2 + k * PI / 5 + phase;
                double rr = (k % 2 == 0) ? cell * 0.42 : cell * 0.18;
                star << bc + QPointF(qCos(a) * rr, qSin(a) * rr);
            }
            p.setBrush(QColor(255, 236, 150));
            p.drawPolygon(star);
            p.setPen(QPen(YELLOW, 2));
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(bc.x() - cell * 0.75, bc.y() - cell * 0.75, cell * 1.5, cell * 1.5),
                      90 * 16, int(360 * 16 * page->bonusFraction()));
            p.setPen(Qt::NoPen);
        }

        // snake: walk the deque from front (head) to rear (tail)
        Deque *body = page->body();
        int n = body->size();
        DequeNode *temp = body->getFront();
        int i = 0;
        while (temp != NULL) {
            double t = n > 1 ? double(i) / (n - 1) : 0;
            QColor col(int(34 + (255 - 34) * t), int(227 + (61 - 227) * t), int(255 + (242 - 255) * t));
            double shrink = i == 0 ? 0 : 1 + 3 * t;
            QRectF seg(g.left() + temp->col * cell + 1 + shrink / 2, g.top() + temp->row * cell + 1 + shrink / 2,
                       cell - 2 - shrink, cell - 2 - shrink);
            QColor halo = col;
            halo.setAlpha(i == 0 ? 100 : 45);
            p.setBrush(halo);
            p.drawRoundedRect(seg.adjusted(-3, -3, 3, 3), cell * 0.42, cell * 0.42);
            p.setBrush(col);
            p.drawRoundedRect(seg, cell * 0.32, cell * 0.32);
            if (i == 0) {                              // eyes on the head
                p.setBrush(QColor(255, 255, 255));
                p.drawEllipse(seg.center() + QPointF(-cell * 0.18, -cell * 0.08), cell * 0.12, cell * 0.12);
                p.drawEllipse(seg.center() + QPointF(cell * 0.18, -cell * 0.08), cell * 0.12, cell * 0.12);
                p.setBrush(BG);
                p.drawEllipse(seg.center() + QPointF(-cell * 0.18, -cell * 0.06), cell * 0.06, cell * 0.06);
                p.drawEllipse(seg.center() + QPointF(cell * 0.18, -cell * 0.06), cell * 0.06, cell * 0.06);
            }
            temp = temp->next;
            i++;
        }

        particles.draw(p);
        for (int k = 0; k < popupCount; k++) {
            QFont f;
            f.setPixelSize(16);
            f.setBold(true);
            p.setFont(f);
            QColor c = popups[k].color;
            c.setAlphaF(qMin(1.0, popups[k].life * 1.5));
            p.setPen(c);
            p.drawText(QRectF(popups[k].x - 40, popups[k].y - 12, 80, 24), Qt::AlignCenter, popups[k].text);
        }

        // overlays
        QString text;
        QColor col = CYAN;
        if (page->state() == 0) text = "PRESS START OR ENTER\nArrow keys / WASD to steer";
        if (page->state() == 2) { text = "PAUSED\nSpace / P to continue"; col = YELLOW; }
        if (page->state() == 3) { text = QString("GAME OVER\nScore %1  -  Enter to play again").arg(page->currentScore()); col = RED; }
        if (!text.isEmpty()) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(6, 5, 18, 175));
            p.drawRoundedRect(g, 12, 12);
            QFont f;
            f.setPixelSize(28);
            f.setBold(true);
            p.setFont(f);
            drawGlowText(p, g, Qt::AlignCenter, text, col);
        }
        if (!hasFocus() && page->state() == 1) {
            QFont f;
            f.setPixelSize(13);
            p.setFont(f);
            p.setPen(YELLOW);
            p.drawText(g.adjusted(0, 6, 0, 0), Qt::AlignTop | Qt::AlignHCenter, "Click the board to steer");
        }
    }

private:
    SnakePage *page;
    QTimer *timer;
    double phase = 0;
    Popup popups[16];
    int popupCount = 0;
};

// =====================================================================
SnakePage::SnakePage(MainWindow *m) : Page(m), keys(KEY_BUFFER) {
    direction = DIR_RIGHT;
    foodR = 5;
    foodC = 18;
    bonusR = bonusC = 0;
    bonusLeft = 0;
    score = 0;
    eaten = 0;
    gameState = 0;
    wrapMode = false;

    QVBoxLayout *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 4, 0);
    v->setSpacing(14);
    v->addWidget(makeHeader("Neon Snake",
                            "Eat to grow, grab the golden bonus before it fades. Walls and your own tail end the run.",
                            "<span style='color:#ff6ec7'>DEQUE</span> body (doubly linked)  -  <span style='color:#ff825a'>CIRCULAR QUEUE</span> keys",
                            "GAME 03", MAGENTA));

    QHBoxLayout *row = new QHBoxLayout;
    row->setSpacing(16);
    QFrame *bcard = makeCard();
    QVBoxLayout *bl = new QVBoxLayout(bcard);
    bl->setContentsMargins(12, 12, 12, 12);
    board = new SnakeBoard(this);
    bl->addWidget(board, 1);
    row->addWidget(bcard, 1);

    QFrame *panel = makeCard();
    panel->setFixedWidth(310);
    QVBoxLayout *pl = new QVBoxLayout(panel);
    pl->setContentsMargins(16, 16, 16, 16);
    pl->setSpacing(9);
    pl->addWidget(makeLabel("MODE", "Section"));
    QFrame *seg = makeCard(nullptr, "InnerCard");
    QHBoxLayout *sgl = new QHBoxLayout(seg);
    sgl->setContentsMargins(4, 4, 4, 4);
    modeBtn[0] = makeButton("Classic walls", "seg");
    modeBtn[1] = makeButton("Portal walls", "seg");
    for (int i = 0; i < 2; i++) {
        modeBtn[i]->setCheckable(true);
        modeBtn[i]->setFocusPolicy(Qt::NoFocus);
        sgl->addWidget(modeBtn[i]);
        connect(modeBtn[i], &QPushButton::clicked, this, [this, i]() { setMode(i == 1); });
    }
    modeBtn[1]->setToolTip("Leave one side, come back on the other");
    pl->addWidget(seg);
    QGridLayout *grid = new QGridLayout;
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(8);
    auto statBox = [&](int r, int c, const QString &title, QLabel *&out, QColor col) {
        QFrame *f = makeCard(nullptr, "InnerCard");
        QVBoxLayout *fl = new QVBoxLayout(f);
        fl->setContentsMargins(10, 7, 10, 7);
        fl->setSpacing(0);
        fl->addWidget(makeLabel(title, "Section"));
        out = new QLabel("0");
        out->setStyleSheet(QString("font-size:22px; font-weight:800; color:%1;").arg(col.name()));
        fl->addWidget(out);
        grid->addWidget(f, r, c);
    };
    statBox(0, 0, "SCORE", scoreLabel, LIME);
    statBox(0, 1, "LENGTH", lengthLabel, MAGENTA);
    statBox(1, 0, "YOUR BEST", bestLabel, YELLOW);
    statBox(1, 1, "SPEED", speedLabel, CYAN);
    pl->addLayout(grid);

    startBtn = makeButton("START", "primary");
    startBtn->setMinimumHeight(42);
    startBtn->setFocusPolicy(Qt::NoFocus);
    pl->addWidget(startBtn);
    QHBoxLayout *b2 = new QHBoxLayout;
    pauseBtn = makeButton("Pause");
    pauseBtn->setFocusPolicy(Qt::NoFocus);
    QPushButton *howBtn = makeButton("How to play");
    howBtn->setFocusPolicy(Qt::NoFocus);
    b2->addWidget(pauseBtn);
    b2->addWidget(howBtn);
    pl->addLayout(b2);

    pl->addStretch();
    QPushButton *dsBtn = makeButton("View snake deque in DS Inspector");
    dsBtn->setFocusPolicy(Qt::NoFocus);
    connect(dsBtn, &QPushButton::clicked, this, [this]() { main->openInspector(DS_DEQUE); });
    pl->addWidget(dsBtn);
    row->addWidget(panel);
    v->addLayout(row, 1);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() { step(); });

    connect(startBtn, &QPushButton::clicked, this, [this]() { startGame(); });
    connect(pauseBtn, &QPushButton::clicked, this, [this]() { togglePause(); });
    connect(howBtn, &QPushButton::clicked, this, [this]() {
        bool wasRunning = (gameState == 1);
        if (wasRunning) togglePause();
        QMessageBox::information(this, "How to play - Neon Snake",
            "Steer with the arrow keys (or W A S D). Green food = +10 and the snake grows.\n"
            "Every 5th food a golden star appears for a few seconds: +50 and +2 length.\n"
            "Classic: walls end the game.  Portal: leave one side, come back on the other.\n\n"
            "Body = DEQUE (doubly linked list): every step insertFront() adds the new head and\n"
            "deleteRear() removes the tail (skipped when you eat). The golden star uses insertRear().\n"
            "Keys = CIRCULAR QUEUE (array of 4): Enqueue on each key press,\n"
            "rear = (rear + 1) % 4; one direction is dequeued per step.");
        board->setFocus();
    });

    // a short resting snake so the board isn't empty before the first game
    snake.insertFront(9, 5);
    snake.insertFront(9, 6);
    snake.insertFront(9, 7);
    setMode(false);
}

void SnakePage::setMode(bool wrap) {
    if (gameState == 1 || gameState == 2) {
        main->toast("Finish this run first - mode changes on the next game", TOAST_INFO);
        modeBtn[0]->setChecked(!wrapMode);
        modeBtn[1]->setChecked(wrapMode);
        return;
    }
    wrapMode = wrap;
    modeBtn[0]->setChecked(!wrap);
    modeBtn[1]->setChecked(wrap);
    board->update();
}

void SnakePage::refresh() {
    updatePanel();
    board->setFocus();
}

void SnakePage::leave() {
    if (gameState == 1) togglePause();
}

void SnakePage::startGame() {
    snake.clear();
    keys.clear();
    snake.insertFront(9, 5);          // rear (tail)
    snake.insertFront(9, 6);
    snake.insertFront(9, 7);          // front (head)
    direction = DIR_RIGHT;
    score = 0;
    eaten = 0;
    bonusLeft = 0;
    placeFood();
    gameState = 1;
    timer->start(130);
    board->particles.clear();
    main->logOp("DEQUE", "Deque::clear(), 3 x insertFront() -> front (9,7) <-> (9,6) <-> rear (9,5)");
    main->logOp("C-QUEUE", "CircularQueue(size 4): front = rear = -1 (empty)");
    pauseBtn->setText("Pause");
    startBtn->setText("RESTART");
    updatePanel();
    board->setFocus();
}

void SnakePage::togglePause() {
    if (gameState == 1) {
        gameState = 2;
        timer->stop();
        pauseBtn->setText("Resume");
    } else if (gameState == 2) {
        gameState = 1;
        timer->start();
        pauseBtn->setText("Pause");
        board->setFocus();
    }
    board->update();
}

// ENQUEUE the key into the circular queue - it is used on a later step
void SnakePage::keyInput(int key) {
    int d = -1;
    if (key == Qt::Key_Up || key == Qt::Key_W) d = DIR_UP;
    if (key == Qt::Key_Right || key == Qt::Key_D) d = DIR_RIGHT;
    if (key == Qt::Key_Down || key == Qt::Key_S) d = DIR_DOWN;
    if (key == Qt::Key_Left || key == Qt::Key_A) d = DIR_LEFT;
    if (key == Qt::Key_Space || key == Qt::Key_P) {
        togglePause();
        return;
    }
    if (key == Qt::Key_Return || key == Qt::Key_Enter) {
        if (gameState == 0 || gameState == 3) startGame();
        return;
    }
    if (d < 0 || gameState != 1) return;
    if (keys.IsFull()) return;           // (rear + 1) % size == front -> ignore extra keys
    keys.Enqueue(d);
    updatePanel();
}

void SnakePage::placeFood() {
    if (snake.size() >= SNAKE_ROWS * SNAKE_COLS - 2) return;
    do {
        foodR = QRandomGenerator::global()->bounded(SNAKE_ROWS);
        foodC = QRandomGenerator::global()->bounded(SNAKE_COLS);
    } while (snake.contains(foodR, foodC) || (bonusLeft > 0 && foodR == bonusR && foodC == bonusC));
}

void SnakePage::placeBonus() {
    do {
        bonusR = QRandomGenerator::global()->bounded(SNAKE_ROWS);
        bonusC = QRandomGenerator::global()->bounded(SNAKE_COLS);
    } while (snake.contains(bonusR, bonusC) || (bonusR == foodR && bonusC == foodC));
    bonusLeft = 60;
}

// One game step
void SnakePage::step() {
    // 1) DEQUEUE the next direction from the circular queue (ignore a U-turn)
    if (!keys.IsEmpty()) {
        int d = keys.Dequeue();
        if ((d + 2) % 4 != direction) direction = d;
    }
    // 2) where does the head go?
    DequeNode *head = snake.getFront();
    int r = head->row, c = head->col;
    if (direction == DIR_UP) r--;
    if (direction == DIR_DOWN) r++;
    if (direction == DIR_LEFT) c--;
    if (direction == DIR_RIGHT) c++;

    if (r < 0 || r >= SNAKE_ROWS || c < 0 || c >= SNAKE_COLS) {
        if (!wrapMode) {
            gameOver("hit the wall");
            return;
        }
        r = (r + SNAKE_ROWS) % SNAKE_ROWS;       // portal: come out on the other side
        c = (c + SNAKE_COLS) % SNAKE_COLS;
    }
    bool ate = (r == foodR && c == foodC);
    bool gotBonus = (bonusLeft > 0 && r == bonusR && c == bonusC);
    // 3) remove the tail first (the head may move into the old tail cell)
    int oldTailR = snake.getRear()->row, oldTailC = snake.getRear()->col;
    if (!ate) snake.deleteRear();
    // 4) SEARCH the deque for a collision
    if (snake.contains(r, c)) {
        if (!ate) snake.insertRear(oldTailR, oldTailC);   // put the tail back for the picture
        gameOver("bit its own tail");
        return;
    }
    // 5) new head node at the front
    snake.insertFront(r, c);
    if (bonusLeft > 0) bonusLeft--;
    if (ate) {
        score += 10;
        eaten++;
        board->particles.burst(board->cellCentre(r, c), LIME, 26, 3.5);
        board->popup(r, c, "+10", LIME);
        main->logOp("DEQUE", QString("ate food: insertFront(%1,%2) without deleteRear() -> size %3")
                                 .arg(r).arg(c).arg(snake.size()));
        placeFood();
        if (eaten % 5 == 0) placeBonus();
        int interval = 130 - (eaten / 4) * 10;
        if (interval < 60) interval = 60;
        timer->setInterval(interval);
    }
    if (gotBonus) {
        score += 50;
        bonusLeft = 0;
        DequeNode *tail = snake.getRear();
        snake.insertRear(tail->row, tail->col);   // grow by two at the tail
        snake.insertRear(tail->row, tail->col);
        board->particles.burst(board->cellCentre(r, c), YELLOW, 50, 5);
        board->popup(r, c, "+50", YELLOW);
        main->logOp("DEQUE", QString("golden bonus: 2 x insertRear() -> size %1").arg(snake.size()));
    }
    updatePanel();
}

void SnakePage::gameOver(const QString &reason) {
    timer->stop();
    gameState = 3;
    startBtn->setText("PLAY AGAIN");
    board->shake = 14;
    DequeNode *h = snake.getFront();
    if (h != NULL) board->particles.burst(board->cellCentre(h->row, h->col), RED, 60, 6);
    main->logOp("DEQUE", QString("game over (%1): size %2, score %3").arg(reason).arg(snake.size()).arg(score));
    PlayerNode *u = main->currentUser;
    if (u != NULL) {
        u->gamesPlayed++;
        bool best = score > u->snakeBest;
        if (best) u->snakeBest = score;
        main->gameFinished("Neon Snake");
        if (best && score > 0) main->toast(QString("New snake record: %1!").arg(score), TOAST_SUCCESS);
        else main->toast("Game over - the snake " + reason, TOAST_ERROR);
    }
    updatePanel();
}

void SnakePage::updatePanel() {
    scoreLabel->setText(QString::number(score));
    lengthLabel->setText(QString::number(snake.size()));
    bestLabel->setText(main->currentUser ? QString::number(main->currentUser->snakeBest) : "0");
    int interval = timer->isActive() ? timer->interval() : 130;
    speedLabel->setText(QString("x%1").arg(QString::number(130.0 / interval, 'f', 1)));
    pauseBtn->setEnabled(gameState == 1 || gameState == 2);
    for (int i = 0; i < 2; i++) modeBtn[i]->setEnabled(gameState != 1 && gameState != 2);


}
