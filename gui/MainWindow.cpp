#include "MainWindow.h"
#include "Theme.h"
#include "Page.h"
#include "Achievements.h"
#include "LoginPage.h"
#include "HomePage.h"
#include "BallSortPage.h"
#include "TicTacToePage.h"
#include "SnakePage.h"
#include "PlayersPage.h"
#include "DSViewPage.h"

#include <QAbstractButton>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDateTime>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QRandomGenerator>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QVariantAnimation>

using namespace Theme;

// ---------------------------------------------------------------------
//  Sidebar button with an animated hover glow (GUI only)
// ---------------------------------------------------------------------
class NavButton : public QAbstractButton {
public:
    NavButton(const QString &text, int iconType, QColor accent) : icon(iconType), accent(accent) {
        setText(text);
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setMinimumHeight(30);             // can shrink a little on short screens
        setMaximumHeight(42);
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        anim = new QVariantAnimation(this);
        anim->setDuration(180);
        connect(anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            hover = v.toDouble();
            update();
        });
    }

    QSize sizeHint() const override { return QSize(200, 42); }
    QSize minimumSizeHint() const override { return QSize(120, 30); }

protected:
    bool event(QEvent *e) override {
        if (e->type() == QEvent::Enter) animateTo(1.0);
        if (e->type() == QEvent::Leave) animateTo(0.0);
        return QAbstractButton::event(e);
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QRectF r = QRectF(rect()).adjusted(2, 2, -2, -2);
        bool on = isChecked();
        if (on) {
            QLinearGradient g(r.topLeft(), r.topRight());
            QColor a = accent;
            a.setAlpha(70);
            g.setColorAt(0, a);
            a.setAlpha(8);
            g.setColorAt(1, a);
            p.setPen(Qt::NoPen);
            p.setBrush(g);
            p.drawRoundedRect(r, 11, 11);
            // glowing bar on the left
            for (int k = 3; k >= 0; k--) {
                QColor c = accent;
                c.setAlpha(k == 0 ? 255 : 50);
                p.setPen(QPen(c, 3 + k * 3, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(QPointF(r.left() + 2, r.top() + 10), QPointF(r.left() + 2, r.bottom() - 10));
            }
        } else if (hover > 0.01) {
            QColor h(255, 255, 255, int(16 * hover));
            p.setPen(Qt::NoPen);
            p.setBrush(h);
            p.drawRoundedRect(r, 11, 11);
        }
        QColor fg = on ? accent : QColor(int(170 + 70 * hover), int(166 + 70 * hover), int(214 + 30 * hover));
        QIcon ic = makeIcon(icon, fg);
        double shift = 4 * hover;
        ic.paint(&p, QRect(int(r.left() + 16 + shift), int(r.center().y() - 10), 20, 20));
        QFont f = font();
        f.setPixelSize(14);
        f.setBold(on);
        f.setWeight(on ? QFont::Bold : QFont::DemiBold);
        p.setFont(f);
        p.setPen(on ? QColor(255, 255, 255) : fg);
        p.drawText(QRectF(r.left() + 48 + shift, r.top(), r.width() - 50, r.height()), Qt::AlignVCenter | Qt::AlignLeft, text());
    }

private:
    void animateTo(double target) {
        anim->stop();
        anim->setStartValue(hover);
        anim->setEndValue(target);
        anim->start();
    }
    int icon;
    QColor accent;
    double hover = 0;
    QVariantAnimation *anim;
};

// ---------------------------------------------------------------------
//  Player card at the top of the sidebar (avatar, level, XP bar)
// ---------------------------------------------------------------------
class UserCard : public QWidget {
public:
    explicit UserCard(MainWindow *m) : main(m) { setFixedHeight(84); }
protected:
    void paintEvent(QPaintEvent *) override {
        PlayerNode *u = main->currentUser;
        if (u == NULL) return;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
        QLinearGradient bg(r.topLeft(), r.bottomRight());
        bg.setColorAt(0, QColor(34, 227, 255, 26));
        bg.setColorAt(1, QColor(255, 61, 242, 18));
        p.setPen(QPen(QColor(124, 112, 255, 70), 1));
        p.setBrush(bg);
        p.drawRoundedRect(r, 14, 14);
        QString name = QString::fromStdString(u->name);
        p.drawPixmap(int(r.left() + 10), int(r.top() + 12), makeAvatar(name, 46));
        int lvl = playerLevel(u);
        // level badge on the avatar
        QRectF lb(r.left() + 36, r.top() + 44, 26, 16);
        p.setPen(Qt::NoPen);
        p.setBrush(YELLOW);
        p.drawRoundedRect(lb, 8, 8);
        QFont f;
        f.setPixelSize(10);
        f.setBold(true);
        p.setFont(f);
        p.setPen(BG);
        p.drawText(lb, Qt::AlignCenter, QString::number(lvl));
        f.setPixelSize(14);
        p.setFont(f);
        p.setPen(Qt::white);
        QFontMetrics fm(f);
        p.drawText(QRectF(r.left() + 66, r.top() + 10, r.width() - 72, 20), Qt::AlignLeft | Qt::AlignVCenter,
                   fm.elidedText(name, Qt::ElideRight, int(r.width() - 74)));
        f.setPixelSize(11);
        f.setBold(false);
        p.setFont(f);
        p.setPen(MUTED);
        p.drawText(QRectF(r.left() + 66, r.top() + 30, r.width() - 72, 16), Qt::AlignLeft | Qt::AlignVCenter,
                   QString("Level %1  -  %2 pts").arg(lvl).arg(PlayerList::points(u)));
        // XP bar
        QRectF bar(r.left() + 66, r.top() + 52, r.width() - 80, 7);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 25));
        p.drawRoundedRect(bar, 3.5, 3.5);
        QRectF fill = bar;
        fill.setWidth(bar.width() * levelProgress(u) / 100.0);
        QLinearGradient g(bar.topLeft(), bar.topRight());
        g.setColorAt(0, CYAN);
        g.setColorAt(1, MAGENTA);
        p.setBrush(g);
        if (fill.width() > 1) p.drawRoundedRect(fill, 3.5, 3.5);
        p.setPen(MUTED);
        f.setPixelSize(10);
        p.setFont(f);
        p.drawText(QRectF(bar.left(), bar.bottom() + 2, bar.width(), 14), Qt::AlignRight | Qt::AlignVCenter,
                   QString("%1/100 XP to level %2").arg(levelProgress(u)).arg(lvl + 1));
    }
private:
    MainWindow *main;
};

// ---------------------------------------------------------------------
//  App background: painted once, then reused (fast)
// ---------------------------------------------------------------------
class Backdrop : public QWidget {
protected:
    void paintEvent(QPaintEvent *) override {
        if (cache.size() != size()) build();
        QPainter p(this);
        p.drawPixmap(0, 0, cache);
    }
private:
    void build() {
        cache = QPixmap(size());
        QPainter p(&cache);
        p.setRenderHint(QPainter::Antialiasing);
        int w = width(), h = height();
        QLinearGradient bg(0, 0, 0, h);
        bg.setColorAt(0, QColor(12, 9, 34));
        bg.setColorAt(1, QColor(5, 4, 16));
        p.fillRect(rect(), bg);
        struct Orb { double x, y, r; QColor c; };
        Orb orbs[4] = { { 0.22, 0.05, 0.55, QColor(34, 227, 255, 34) },
                        { 0.95, 0.90, 0.55, QColor(255, 61, 242, 30) },
                        { 0.60, 0.45, 0.45, QColor(139, 92, 246, 26) },
                        { 0.05, 0.95, 0.35, QColor(157, 255, 79, 12) } };
        for (int i = 0; i < 4; i++) {
            QPointF c(w * orbs[i].x, h * orbs[i].y);
            double r = w * orbs[i].r;
            QRadialGradient g(c, r);
            QColor col = orbs[i].c;
            g.setColorAt(0, col);
            col.setAlpha(0);
            g.setColorAt(1, col);
            p.setPen(Qt::NoPen);
            p.setBrush(g);
            p.drawEllipse(c, r, r);
        }
        // stars (fixed seed so they don't jump on resize)
        QRandomGenerator rng(2026);
        for (int i = 0; i < 160; i++) {
            double x = rng.bounded(w > 0 ? w : 1), y = rng.bounded(h > 0 ? h : 1);
            int a = 20 + rng.bounded(70);
            p.setBrush(QColor(255, 255, 255, a));
            double s = 0.6 + rng.generateDouble() * 1.2;
            p.drawEllipse(QPointF(x, y), s, s);
        }
        // perspective grid at the bottom
        double horizon = h * 0.72;
        for (int i = -24; i <= 24; i++) {
            p.setPen(QPen(QColor(139, 92, 246, 22), 1));
            p.drawLine(QPointF(w / 2.0 + i * 22, horizon), QPointF(w / 2.0 + i * (w / 10.0), h));
        }
        for (int k = 1; k < 14; k++) {
            double t = k / 14.0;
            double y = horizon + (h - horizon) * t * t;
            p.setPen(QPen(QColor(34, 227, 255, int(8 + 30 * t)), 1));
            p.drawLine(QPointF(0, y), QPointF(w, y));
        }
        QLinearGradient fade(0, horizon - 30, 0, horizon + 40);
        fade.setColorAt(0, QColor(8, 6, 24, 255));
        fade.setColorAt(1, QColor(8, 6, 24, 0));
        p.fillRect(QRectF(0, horizon - 30, w, 70), fade);
    }
    QPixmap cache;
};

// =====================================================================
MainWindow::MainWindow() : QWidget(nullptr) {
    setObjectName("Root");
    setWindowTitle("U&U Arcade");
    resize(1400, 900);
    setMinimumSize(1100, 680);

    currentUser = NULL;
    currentPage = -1;
    opLog = nullptr;
    toastLabel = nullptr;
    opCount = 0;
    toastId = 0;

    // window icon (painted, no image file)
    QPixmap icon(64, 64);
    icon.fill(Qt::transparent);
    {
        QPainter p(&icon);
        p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient g(0, 0, 64, 64);
        g.setColorAt(0, CYAN);
        g.setColorAt(1, MAGENTA);
        p.setBrush(QColor(15, 13, 35));
        p.setPen(QPen(QBrush(g), 4));
        p.drawRoundedRect(4, 4, 56, 56, 14, 14);
        QFont f;
        f.setPixelSize(22);
        f.setBold(true);
        p.setFont(f);
        p.setPen(CYAN);
        p.drawText(QRect(0, 0, 64, 64), Qt::AlignCenter, "U&U");
    }
    setWindowIcon(QIcon(icon));

    // ---- circular list for the Home carousel ----
    carousel.addGame("Ball Sort Puzzle",
                     "Sort the glowing balls so every tube holds one colour. Only the top ball can move - plan ahead!",
                     "Array stack per tube  -  Undo + Redo stacks", PAGE_BALLSORT);
    carousel.addGame("Tic-Tac-Toe",
                     "Beat a friend or a minimax AI with three difficulty levels. Undo any move and replay the match.",
                     "Circular list turns  -  Undo stack  -  Replay queue", PAGE_TTT);
    carousel.addGame("Neon Snake",
                     "Steer, eat, grow and chase golden bonus food. Walls and your own tail end the run.",
                     "Deque body (doubly linked)  -  Circular queue for keys", PAGE_SNAKE);

    // ---- screens ----
    rootStack = new QStackedLayout(this);
    rootStack->setContentsMargins(0, 0, 0, 0);
    loginPage = new LoginPage(this);
    rootStack->addWidget(loginPage);
    shell = new Backdrop;
    shell->setObjectName("Shell");
    rootStack->addWidget(shell);
    buildShell();

    // ---- toast message ----
    toastLabel = new QLabel(this);
    toastLabel->setWordWrap(true);
    toastLabel->setMinimumWidth(300);
    toastLabel->setMaximumWidth(440);
    toastLabel->hide();

    openDatabase();
    rootStack->setCurrentIndex(0);
}

// ---------------------------------------------------------------------
void MainWindow::buildShell() {
    QHBoxLayout *outer = new QHBoxLayout(shell);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // ---------------- sidebar ----------------
    QFrame *side = new QFrame;
    side->setObjectName("Sidebar");
    side->setFixedWidth(252);
    QVBoxLayout *s = new QVBoxLayout(side);
    s->setContentsMargins(14, 20, 14, 16);
    s->setSpacing(2);

    QLabel *logo = new QLabel("<span style='color:#22e3ff'>U&amp;U</span> "
                              "<span style='color:#ffffff'>ARCADE</span>");
    QFont lf;
    lf.setPixelSize(25);
    lf.setBold(true);
    lf.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
    logo->setFont(lf);
    logo->setContentsMargins(8, 0, 0, 0);
    addGlow(logo, CYAN, 22);
    s->addWidget(logo);
    QLabel *sub = makeLabel("DATA STRUCTURES  -  DS-02", "Section");
    sub->setContentsMargins(10, 0, 0, 0);
    s->addWidget(sub);
    s->addSpacing(14);

    userCard = new UserCard(this);
    s->addWidget(userCard);
    s->addSpacing(12);

    const char *names[PAGE_COUNT] = { "Home", "Ball Sort", "Tic-Tac-Toe", "Neon Snake",
                                      "Players", "DS Inspector" };
    const int icons[PAGE_COUNT] = { 0, 1, 2, 3, 4, 6 };
    for (int i = 0; i < PAGE_COUNT; i++) {
        if (i == PAGE_BALLSORT) { s->addSpacing(6); QLabel *l = makeLabel("GAMES", "Section"); l->setContentsMargins(12, 0, 0, 2); s->addWidget(l); }
        if (i == PAGE_PLAYERS)  { s->addSpacing(8); QLabel *l = makeLabel("RECORDS", "Section"); l->setContentsMargins(12, 0, 0, 2); s->addWidget(l); }
        if (i == PAGE_DSVIEW)   { s->addSpacing(8); QLabel *l = makeLabel("LEARN", "Section"); l->setContentsMargins(12, 0, 0, 2); s->addWidget(l); }
        QColor accent = (i >= PAGE_BALLSORT && i <= PAGE_SNAKE) ? gameColor(i) : CYAN;
        NavButton *b = new NavButton(names[i], icons[i], accent);
        navButtons[i] = b;
        s->addWidget(b);
        connect(b, &QAbstractButton::clicked, this, [this, i]() { goToPage(i); });
    }
    s->addStretch();

    NavButton *logoutBtn = new NavButton("Log out", 7, CYAN);
    logoutBtn->setCheckable(false);
    connect(logoutBtn, &QAbstractButton::clicked, this, [this]() { logout(); });
    s->addWidget(logoutBtn);
    NavButton *exitBtn = new NavButton("Exit", 8, RED);
    exitBtn->setCheckable(false);
    connect(exitBtn, &QAbstractButton::clicked, this, [this]() { close(); });
    s->addWidget(exitBtn);
    outer->addWidget(side);

    // ---------------- right side ----------------
    QWidget *right = new QWidget;
    QVBoxLayout *r = new QVBoxLayout(right);
    r->setContentsMargins(26, 20, 26, 14);
    r->setSpacing(12);

    content = new QStackedWidget;
    ballSort  = new BallSortPage(this);
    ticTacToe = new TicTacToePage(this);
    snake     = new SnakePage(this);
    pages[PAGE_HOME]     = new HomePage(this);
    pages[PAGE_BALLSORT] = ballSort;
    pages[PAGE_TTT]      = ticTacToe;
    pages[PAGE_SNAKE]    = snake;
    pages[PAGE_PLAYERS]  = new PlayersPage(this);
    pages[PAGE_DSVIEW]   = new DSViewPage(this);
    // every page gets its own scroll area: a tall page scrolls on a small
    // screen without making the other pages tall as well
    for (int i = 0; i < PAGE_COUNT; i++) {
        QScrollArea *sa = new QScrollArea;
        sa->setWidgetResizable(true);
        sa->setFrameShape(QFrame::NoFrame);
        sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        sa->setStyleSheet("QScrollArea { background: transparent; }"
                          "QScrollArea > QWidget > QWidget { background: transparent; }");
        sa->setWidget(pages[i]);
        content->addWidget(sa);
    }
    r->addWidget(content, 1);

    // ---------------- operation log ----------------
    QFrame *logCard = makeCard();
    QVBoxLayout *lc = new QVBoxLayout(logCard);
    lc->setContentsMargins(14, 7, 14, 7);
    lc->setSpacing(6);
    QHBoxLayout *lh = new QHBoxLayout;
    QLabel *dot = new QLabel;
    dot->setFixedSize(9, 9);
    dot->setStyleSheet("background:#9dff4f; border-radius:4px;");
    addGlow(dot, LIME, 14);
    lh->addWidget(dot);
    lh->addWidget(makeLabel("LIVE DATA STRUCTURE LOG", "Section"));
    QLabel *hint = makeLabel("every click  ->  the list / stack / queue function it runs", "Muted");
    hint->setStyleSheet("font-size:12px;");
    lh->addWidget(hint);
    lh->addStretch();
    opCountLabel = makeLabel("0 operations", "Chip");
    lh->addWidget(opCountLabel);
    QPushButton *clearLog = makeButton("Clear");
    clearLog->setFixedHeight(28);
    clearLog->setStyleSheet("padding:2px 12px; font-size:12px;");
    QPushButton *toggleLog = makeButton("Hide");
    toggleLog->setFixedHeight(28);
    toggleLog->setStyleSheet("padding:2px 12px; font-size:12px;");
    lh->addWidget(clearLog);
    lh->addWidget(toggleLog);
    lc->addLayout(lh);
    opLog = new QTextBrowser;
    opLog->setObjectName("OpLog");
    opLog->setFixedHeight(84);
    opLog->setFocusPolicy(Qt::NoFocus);
    opLog->document()->setMaximumBlockCount(400);
    opLog->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    lc->addWidget(opLog);
    connect(toggleLog, &QPushButton::clicked, this, [this, toggleLog]() {
        opLog->setVisible(!opLog->isVisible());
        toggleLog->setText(opLog->isVisible() ? "Hide" : "Show");
    });
    connect(clearLog, &QPushButton::clicked, this, [this]() { opLog->clear(); });
    r->addWidget(logCard);

    outer->addWidget(right, 1);
}

// ---------------------------------------------------------------------
void MainWindow::openDatabase() {
    QString path = QCoreApplication::applicationDirPath() + "/uu_arcade.db";
    if (!db.open(path)) {
        logOp("DATABASE", "open() failed: " + db.lastError() + "  (running with sample data in memory)", false);
        seedSampleData();
        return;
    }
    int p = db.loadPlayers(players);
    logOp("DATABASE", QString("loaded %1 players -> PlayerList::insertAtEnd()").arg(p));
    if (players.isEmpty()) {
        seedSampleData();
        saveData();
    }
}

// Sample data for the first run (password for all: 1234)
void MainWindow::seedSampleData() {
    std::string pw = hashPassword("1234").toStdString();
    struct Seed { int id; const char *name; int games, bsWins, bsBest, ttt, snakeBest; };
    Seed seeds[] = {
        { 251201000, "Demo Player",          6, 2, 1100, 2, 200 },
        { 251201008, "Muhammad Ubaid Ullah", 8, 2, 1200, 3, 250 },
        { 251201041, "Umair Shamsher",       8, 2, 1200, 3, 250 },
        { 1001,      "Ayesha Khan",          5, 1,  950, 2, 150 },
        { 1002,      "Hamza Ali",            4, 0,    0, 2, 320 },
        { 1003,      "Fatima Noor",          3, 1,  760, 0,  90 },
    };
    for (int i = 0; i < 6; i++) {
        players.insertAtEnd(seeds[i].id, seeds[i].name, pw);
        PlayerNode *p = players.searchById(seeds[i].id);
        p->gamesPlayed  = seeds[i].games;
        p->ballSortWins = seeds[i].bsWins;
        p->ballSortBest = seeds[i].bsBest;
        p->tttWins      = seeds[i].ttt;
        p->snakeBest    = seeds[i].snakeBest;
    }
    logOp("SINGLY", "sample data: 6 x PlayerList::insertAtEnd()");
}

void MainWindow::saveData() {
    bool ok = db.savePlayers(players);
    if (db.isOpen())
        logOp("DATABASE", QString("saved %1 players (traverse head -> NULL)").arg(players.countNodes()), ok);
}

// ---------------------------------------------------------------------
void MainWindow::logOp(const QString &structure, const QString &operation, bool ok) {
    if (opLog == nullptr) return;            // log panel not built yet
    QColor c = MUTED;
    if (structure == "SINGLY")   c = CYAN;
    if (structure == "DOUBLY")   c = MAGENTA;
    if (structure == "CIRCULAR") c = LIME;
    if (structure == "STACK")    c = YELLOW;
    if (structure == "QUEUE")    c = ORANGE;
    if (structure == "C-QUEUE")  c = QColor(255, 130, 90);
    if (structure == "DEQUE")    c = QColor(255, 110, 199);
    if (structure == "DATABASE") c = QColor(167, 139, 250);
    QString time = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString tag = QString("&nbsp;%1&nbsp;").arg(structure);
    QString html = QString("<span style='color:#5f5a92'>%1</span>&nbsp;&nbsp;"
                           "<span style='background-color:%2; color:#07061a; font-weight:bold'>%3</span>&nbsp;&nbsp;"
                           "<span style='color:%4; font-weight:bold'>%5</span>&nbsp;&nbsp;"
                           "<span style='color:%6'>%7</span>")
                       .arg(time, c.name(), tag, ok ? "#9dff4f" : "#ff4d6d", ok ? "OK " : "ERR",
                            ok ? "#d8d4ff" : "#ff8fa3", operation.toHtmlEscaped());
    opLog->append(html);
    opLog->verticalScrollBar()->setValue(opLog->verticalScrollBar()->maximum());
    opCount++;
    opCountLabel->setText(QString("%1 operations").arg(opCount));
}

void MainWindow::toast(const QString &message, int kind) {
    if (toastLabel == nullptr) return;
    QString col = "#22e3ff", title = "INFO";
    if (kind == TOAST_SUCCESS) { col = "#9dff4f"; title = "SUCCESS"; }
    if (kind == TOAST_ERROR)   { col = "#ff4d6d"; title = "ERROR"; }
    toastLabel->setText(QString("<span style='color:%1; font-size:10px; font-weight:800'>%2</span><br>"
                                "<span style='color:#ffffff; font-size:13px'>%3</span>")
                            .arg(col, title, message.toHtmlEscaped()));
    toastLabel->setStyleSheet(QString("background: rgba(18, 15, 44, 240); border:1px solid %1;"
                                      "border-left:5px solid %1; border-radius:14px; padding:10px 16px;").arg(col));
    toastLabel->adjustSize();
    toastLabel->show();
    toastLabel->raise();
    // slide in from the right
    QPropertyAnimation *a = new QPropertyAnimation(toastLabel, "pos", this);
    a->setDuration(260);
    a->setStartValue(QPoint(width(), 22));
    a->setEndValue(QPoint(width() - toastLabel->width() - 28, 22));
    a->setEasingCurve(QEasingCurve::OutCubic);
    a->start(QAbstractAnimation::DeleteWhenStopped);
    int id = ++toastId;
    QTimer::singleShot(2900, this, [this, id]() {
        if (id == toastId) toastLabel->hide();
    });
}

void MainWindow::placeToast() {
    toastLabel->adjustSize();
    toastLabel->move(width() - toastLabel->width() - 28, 22);
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if (toastLabel != nullptr && toastLabel->isVisible()) placeToast();
    if (opLog != nullptr) opLog->setFixedHeight(height() < 860 ? 62 : 84);   // compact log on small screens
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (currentPage >= 0) pages[currentPage]->leave();
    saveData();
    event->accept();
}

// ---------------------------------------------------------------------
void MainWindow::goToPage(int index) {
    if (index < 0 || index >= PAGE_COUNT) return;
    if (currentPage >= 0 && currentPage != index) pages[currentPage]->leave();
    bool changed = (currentPage != index);
    currentPage = index;
    content->setCurrentIndex(index);
    for (int i = 0; i < PAGE_COUNT; i++)
        navButtons[i]->setChecked(i == index);
    pages[index]->refresh();

    if (changed) {                                // fade the new screen in
        Page *page = pages[index];
        QGraphicsOpacityEffect *eff = new QGraphicsOpacityEffect(page);
        eff->setOpacity(0.0);
        page->setGraphicsEffect(eff);
        QPropertyAnimation *a = new QPropertyAnimation(eff, "opacity", this);
        a->setDuration(280);
        a->setStartValue(0.0);
        a->setEndValue(1.0);
        a->setEasingCurve(QEasingCurve::OutCubic);
        connect(a, &QPropertyAnimation::finished, page, [page]() { page->setGraphicsEffect(nullptr); });
        a->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void MainWindow::loginAs(PlayerNode *player) {
    currentUser = player;
    refreshUserChip();
    rootStack->setCurrentIndex(1);
    currentPage = -1;
    goToPage(PAGE_HOME);
    toast("Welcome, " + QString::fromStdString(player->name) + "!", TOAST_SUCCESS);
}

void MainWindow::logout() {
    if (currentPage >= 0) pages[currentPage]->leave();
    saveData();
    logOp("SINGLY", QString("logout: player %1").arg(currentUser ? currentUser->id : 0));
    currentUser = NULL;
    currentPage = -1;
    loginPage->refresh();
    rootStack->setCurrentIndex(0);
}

void MainWindow::openInspector(int mode) {
    goToPage(PAGE_DSVIEW);
    ((DSViewPage*)pages[PAGE_DSVIEW])->setMode(mode);
}

void MainWindow::refreshUserChip() {
    userCard->update();
}

// A game finished: the player's stats changed, so refresh the card and save
void MainWindow::gameFinished(const QString &game) {
    logOp("SINGLY", QString("%1 finished - player node %2 updated").arg(game).arg(currentUser ? currentUser->id : 0));
    refreshUserChip();
    saveData();
}
