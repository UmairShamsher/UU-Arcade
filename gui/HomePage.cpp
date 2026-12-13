#include "HomePage.h"
#include "MainWindow.h"
#include "Achievements.h"
#include "GameArt.h"

#include <QDateTime>
#include <QVariantAnimation>

using namespace Theme;

// ---------------------------------------------------------------------
//  Hero banner: avatar, name, level and XP bar (painted)
// ---------------------------------------------------------------------
class HeroBanner : public QWidget {
public:
    explicit HeroBanner(MainWindow *m) : main(m) {
        setMinimumHeight(170);
        anim = new QVariantAnimation(this);
        anim->setDuration(900);
        anim->setEasingCurve(QEasingCurve::OutCubic);
        connect(anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            xpShown = v.toDouble();
            update();
        });
    }
    double shimmer = 0;

    void replay() {                     // animate the XP bar from 0
        if (main->currentUser == NULL) return;
        anim->stop();
        anim->setStartValue(0.0);
        anim->setEndValue(levelProgress(main->currentUser) / 100.0);
        anim->start();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        PlayerNode *u = main->currentUser;
        if (u == NULL) return;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);

        QLinearGradient bg(r.topLeft(), r.bottomRight());
        bg.setColorAt(0, QColor(30, 22, 78, 235));
        bg.setColorAt(0.55, QColor(20, 16, 52, 235));
        bg.setColorAt(1, QColor(48, 14, 70, 235));
        p.setPen(Qt::NoPen);
        p.setBrush(bg);
        p.drawRoundedRect(r, 22, 22);
        p.save();
        QPainterPath clip;
        clip.addRoundedRect(r, 22, 22);
        p.setClipPath(clip);
        // decorative rings and a moving shimmer
        for (int i = 0; i < 4; i++) {
            QColor c = i % 2 ? MAGENTA : CYAN;
            c.setAlpha(28);
            p.setPen(QPen(c, 2));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(r.right() - 120, r.center().y()), 70.0 + i * 36, 70.0 + i * 36);
        }
        double sx = r.left() + fmod(shimmer * 220, r.width() + 400) - 200;
        QLinearGradient sh(QPointF(sx, 0), QPointF(sx + 160, 0));
        sh.setColorAt(0, QColor(255, 255, 255, 0));
        sh.setColorAt(0.5, QColor(255, 255, 255, 14));
        sh.setColorAt(1, QColor(255, 255, 255, 0));
        p.fillRect(r, sh);
        p.restore();
        QLinearGradient border(r.topLeft(), r.topRight());
        border.setColorAt(0, QColor(34, 227, 255, 160));
        border.setColorAt(1, QColor(255, 61, 242, 160));
        p.setPen(QPen(QBrush(border), 1.5));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r, 22, 22);

        // avatar with glow ring
        QString name = QString::fromStdString(u->name);
        QPointF ac(r.left() + 84, r.center().y());
        for (int k = 3; k >= 1; k--) {
            QColor c = CYAN;
            c.setAlpha(26);
            p.setPen(QPen(c, 4 + k * 5));
            p.drawEllipse(ac, 50.0, 50.0);
        }
        p.drawPixmap(int(ac.x() - 50), int(ac.y() - 50), makeAvatar(name, 100));
        int lvl = playerLevel(u);
        QRectF lb(ac.x() - 30, ac.y() + 40, 60, 22);
        p.setPen(Qt::NoPen);
        p.setBrush(YELLOW);
        p.drawRoundedRect(lb, 11, 11);
        QFont f;
        f.setPixelSize(12);
        f.setBold(true);
        p.setFont(f);
        p.setPen(BG);
        p.drawText(lb, Qt::AlignCenter, QString("LV %1").arg(lvl));

        // text
        double tx = r.left() + 160;
        f.setPixelSize(12);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 3);
        p.setFont(f);
        p.setPen(CYAN);
        p.drawText(QPointF(tx, r.top() + 42), "WELCOME BACK");
        f.setLetterSpacing(QFont::AbsoluteSpacing, 0);
        f.setPixelSize(32);
        p.setFont(f);
        p.setPen(Qt::white);
        QFontMetrics fm(f);
        p.drawText(QPointF(tx, r.top() + 80), fm.elidedText(name, Qt::ElideRight, int(r.width() * 0.42)));
        f.setPixelSize(13);
        f.setBold(false);
        p.setFont(f);
        p.setPen(QColor(200, 196, 240));
        p.drawText(QPointF(tx, r.top() + 106), QString("Level %1   -   %2 points   -   %3 games played")
                                                   .arg(lvl).arg(PlayerList::points(u)).arg(u->gamesPlayed));
        // XP bar
        QRectF bar(tx, r.top() + 122, qMin(420.0, r.width() * 0.4), 12);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 22));
        p.drawRoundedRect(bar, 6, 6);
        QRectF fill = bar;
        fill.setWidth(bar.width() * xpShown);
        if (fill.width() > 2) {
            QLinearGradient g(bar.topLeft(), bar.topRight());
            g.setColorAt(0, CYAN);
            g.setColorAt(0.5, PURPLE);
            g.setColorAt(1, MAGENTA);
            p.setBrush(QColor(124, 108, 255, 60));
            p.drawRoundedRect(fill.adjusted(-2, -3, 2, 3), 8, 8);
            p.setBrush(g);
            p.drawRoundedRect(fill, 6, 6);
        }
        f.setPixelSize(11);
        p.setFont(f);
        p.setPen(MUTED);
        p.drawText(QRectF(bar.left(), bar.bottom() + 4, bar.width(), 16), Qt::AlignLeft,
                   QString("%1 / 100 XP  -  next level at %2 points").arg(levelProgress(u)).arg(lvl * 100));

        // quick stats on the right
        struct S { QString label; int value; QColor c; };
        S stats[4] = { { "GAMES", u->gamesPlayed, CYAN },
                       { "WINS", u->ballSortWins + u->tttWins, LIME },
                       { "SNAKE BEST", u->snakeBest, MAGENTA },
                       { "BALL SORT BEST", u->ballSortBest, YELLOW } };
        double bw = 108, bh = 64, gap = 10;
        double bx0 = r.right() - 2 * bw - gap - 24;
        if (bx0 < bar.right() + 30) return;               // not enough room
        for (int i = 0; i < 4; i++) {
            QRectF b(bx0 + (i % 2) * (bw + gap), r.top() + 22 + (i / 2) * (bh + gap), bw, bh);
            p.setPen(QPen(QColor(stats[i].c.red(), stats[i].c.green(), stats[i].c.blue(), 90), 1));
            p.setBrush(QColor(8, 7, 24, 150));
            p.drawRoundedRect(b, 12, 12);
            f.setPixelSize(10);
            f.setBold(true);
            p.setFont(f);
            p.setPen(stats[i].c);
            p.drawText(b.adjusted(12, 8, -8, 0), Qt::AlignLeft | Qt::AlignTop, stats[i].label);
            f.setPixelSize(24);
            p.setFont(f);
            p.setPen(Qt::white);
            p.drawText(b.adjusted(12, 0, -8, -6), Qt::AlignLeft | Qt::AlignBottom, QString::number(stats[i].value));
        }
    }

private:
    MainWindow *main;
    QVariantAnimation *anim;
    double xpShown = 0;
};

// ---------------------------------------------------------------------
//  Big animated art of the featured game
// ---------------------------------------------------------------------
class CarouselArt : public QWidget {
public:
    int game = 1;
    double phase = 0;
    double slide = 1.0;          // 0..1 entrance animation
    CarouselArt() { setMinimumSize(250, 240); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setOpacity(0.3 + 0.7 * slide);
        QRectF r = QRectF(rect()).adjusted(2, 2, -2, -2);
        r.translate((1 - slide) * 40, 0);
        GameArt::draw(p, r, game, phase, 18);
    }
};

// =====================================================================
HomePage::HomePage(MainWindow *m) : Page(m) {
    phase = 0;
    QVBoxLayout *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 4, 0);
    v->setSpacing(18);

    hero = new HeroBanner(m);
    v->addWidget(hero);

    // ---------------- featured game carousel (circular linked list) ----------------
    QFrame *car = makeCard();
    QHBoxLayout *cl = new QHBoxLayout(car);
    cl->setContentsMargins(18, 18, 24, 18);
    cl->setSpacing(26);
    art = new CarouselArt;
    cl->addWidget(art, 5);
    QVBoxLayout *info = new QVBoxLayout;
    info->setSpacing(8);
    QHBoxLayout *posRow = new QHBoxLayout;
    posRow->addWidget(makeLabel("CHOOSE A GAME", "Eyebrow"));
    cardPos = makeLabel("", "Section");
    posRow->addWidget(cardPos);
    posRow->addStretch();
    QLabel *circ = makeLabel("CIRCULAR LIST", "Chip");
    circ->setStyleSheet("color:#9dff4f; border-color:rgba(157,255,79,120);");
    posRow->addWidget(circ);
    info->addLayout(posRow);
    cardTitle = new QLabel;
    QFont tf;
    tf.setPixelSize(36);
    tf.setBold(true);
    cardTitle->setFont(tf);
    info->addWidget(cardTitle);
    cardTag = makeLabel("", "Muted");
    cardTag->setWordWrap(true);
    cardTag->setStyleSheet("font-size:15px;");
    info->addWidget(cardTag);
    cardDs = new QLabel;
    cardDs->setWordWrap(true);
    info->addWidget(cardDs);
    info->addStretch();
    QHBoxLayout *ctrl = new QHBoxLayout;
    ctrl->setSpacing(10);
    QPushButton *prevBtn = makeButton("<", "round");
    QPushButton *nextBtn = makeButton(">", "round");
    prevBtn->setFixedSize(46, 46);
    nextBtn->setFixedSize(46, 46);
    prevBtn->setToolTip("GameCarousel::previous()");
    nextBtn->setToolTip("GameCarousel::next()  - current = current->next");
    dots = new QLabel;
    dots->setStyleSheet("font-size:18px;");
    playBtn = makeButton("PLAY NOW", "primary");
    playBtn->setMinimumSize(140, 46);
    ctrl->addWidget(prevBtn);
    ctrl->addWidget(nextBtn);
    ctrl->addSpacing(6);
    ctrl->addWidget(dots);
    ctrl->addStretch();
    ctrl->addWidget(playBtn);
    info->addLayout(ctrl);
    QLabel *note = makeLabel("After the last game the arrow goes back to the first one - that is the circular list.", "Muted");
    note->setStyleSheet("font-size:12px;");
    info->addWidget(note);
    cl->addLayout(info, 6);
    v->addWidget(car, 1);

    connect(prevBtn, &QPushButton::clicked, this, [this]() { rotateCarousel(false, true); });
    connect(nextBtn, &QPushButton::clicked, this, [this]() { rotateCarousel(true, true); });
    connect(playBtn, &QPushButton::clicked, this, [this]() {
        GameCardNode *g = main->carousel.getCurrent();
        if (g != NULL) main->goToPage(g->pageIndex);
    });

    animTimer = new QTimer(this);
    connect(animTimer, &QTimer::timeout, this, [this]() {
        phase += 0.04;
        art->phase = phase;
        if (art->slide < 1.0) art->slide = qMin(1.0, art->slide + 0.08);
        art->update();
        hero->shimmer = phase;
        hero->update();
    });
    autoTimer = new QTimer(this);
    connect(autoTimer, &QTimer::timeout, this, [this]() { rotateCarousel(true, false); });
}

// manual turns are logged; the automatic turn every 7 s is not (keeps the log readable)
void HomePage::rotateCarousel(bool forward, bool manual) {
    if (forward) main->carousel.next();
    else main->carousel.previous();
    if (manual) {
        main->logOp("CIRCULAR", forward ? "GameCarousel::next() -> current = current->next"
                                        : "GameCarousel::previous() -> walked round to the node before current");
        autoTimer->start(7000);
    }
    art->slide = 0;
    showCard();
}

void HomePage::showCard() {
    GameCardNode *g = main->carousel.getCurrent();
    if (g == NULL) return;
    int pos = main->carousel.currentPosition();
    int n = main->carousel.countNodes();
    QColor acc = gameColor(g->pageIndex);
    cardPos->setText(QString("   %1 / %2").arg(pos).arg(n));
    cardTitle->setText(QString::fromStdString(g->title));
    cardTitle->setStyleSheet(QString("color:%1;").arg(acc.name()));
    cardTag->setText(QString::fromStdString(g->tagline));
    cardDs->setText(QString("<span style='color:#928dbe'>Data structures:</span> "
                            "<span style='color:%1; font-weight:700'>%2</span>")
                        .arg(acc.name(), QString::fromStdString(g->dataStructures).toHtmlEscaped()));
    QString d;
    for (int i = 1; i <= n; i++)
        d += (i == pos) ? QString("<span style='color:%1'>&#9679;</span> ").arg(acc.name())
                        : "<span style='color:#3a3570'>&#9679;</span> ";
    dots->setText(d);
    art->game = g->pageIndex;
    art->update();
}

void HomePage::leave() {
    animTimer->stop();
    autoTimer->stop();
}

void HomePage::refresh() {
    if (main->currentUser == NULL) return;
    hero->replay();
    showCard();
    animTimer->start(40);
    autoTimer->start(7000);
}
