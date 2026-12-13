#ifndef SPLASHSCREEN_H
#define SPLASHSCREEN_H

// ---------------------------------------------------------------------
//  Animated start-up screen (GUI only). Click to skip.
// ---------------------------------------------------------------------

#include <QWidget>
#include <QTimer>
#include <QPainter>
#include <QMouseEvent>
#include <functional>
#include "Theme.h"
#include "GameArt.h"

class SplashScreen : public QWidget {
public:
    std::function<void()> onFinished;

    SplashScreen() {
        setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setFixedSize(720, 430);
        timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() {
            elapsed += 0.016;
            progress = qMin(1.0, elapsed / 2.6);
            update();
            if (progress >= 1.0) finish();
        });
    }

    void start() {
        elapsed = 0;
        timer->start(16);
    }

    void setProgress(double p) {               // used by the test screenshots
        elapsed = p * 2.6;
        progress = p;
        update();
    }

protected:
    void mousePressEvent(QMouseEvent *) override { finish(); }

    void paintEvent(QPaintEvent *) override {
        using namespace Theme;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QRectF r = QRectF(rect()).adjusted(14, 14, -14, -14);

        // card
        QLinearGradient bg(r.topLeft(), r.bottomRight());
        bg.setColorAt(0, QColor(22, 17, 56));
        bg.setColorAt(1, QColor(7, 6, 20));
        p.setPen(Qt::NoPen);
        p.setBrush(bg);
        p.drawRoundedRect(r, 26, 26);
        QRadialGradient orb(QPointF(r.left() + 120, r.top() + 60), 300);
        orb.setColorAt(0, QColor(34, 227, 255, 50));
        orb.setColorAt(1, QColor(34, 227, 255, 0));
        p.setBrush(orb);
        p.drawRoundedRect(r, 26, 26);
        QRadialGradient orb2(QPointF(r.right() - 80, r.bottom() - 40), 300);
        orb2.setColorAt(0, QColor(255, 61, 242, 45));
        orb2.setColorAt(1, QColor(255, 61, 242, 0));
        p.setBrush(orb2);
        p.drawRoundedRect(r, 26, 26);
        QLinearGradient border(r.topLeft(), r.bottomRight());
        border.setColorAt(0, CYAN);
        border.setColorAt(0.5, PURPLE);
        border.setColorAt(1, MAGENTA);
        p.setPen(QPen(QBrush(border), 2));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r, 26, 26);

        // four game previews spinning slowly in a ring
        double phase = elapsed * 2;
        for (int i = 0; i < 3; i++) {
            double a = elapsed * 0.5 + i * 2 * PI / 3;
            QPointF c(r.center().x() + qCos(a) * 210, r.top() + 82 + qSin(a) * 16);
            double depth = (qSin(a) + 1) / 2;          // 0 = back, 1 = front
            double w = 74 + 34 * depth;
            p.setOpacity(0.25 + 0.6 * depth);
            GameArt::draw(p, QRectF(c.x() - w / 2, c.y() - w * 0.32, w, w * 0.64), i + 1, phase, 10);
        }
        p.setOpacity(1.0);

        // title
        QFont f;
        f.setPixelSize(64);
        f.setBold(true);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 4);
        p.setFont(f);
        double pulse = 0.5 + 0.5 * qSin(elapsed * 5);
        QColor cy = CYAN;
        cy.setAlpha(int(200 + 55 * pulse));
        drawGlowText(p, QRectF(r.left(), r.top() + 150, r.width(), 80), Qt::AlignCenter, "U&U ARCADE", cy);
        f.setPixelSize(14);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 6);
        f.setBold(true);
        p.setFont(f);
        p.setPen(QColor(200, 196, 240));
        p.drawText(QRectF(r.left(), r.top() + 232, r.width(), 24), Qt::AlignCenter, "THREE GAMES  -  SEVEN DATA STRUCTURES");

        // loading steps
        const char *steps[6] = { "Building PlayerList (singly linked list)...",
                                 "Linking the snake deque (doubly linked list)...",
                                 "Closing the circle (circular lists)...",
                                 "Stacking the tubes (array stacks)...",
                                 "Warming up the queues...",
                                 "Ready!" };
        int step = qMin(5, int(progress * 6));
        f.setPixelSize(13);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 0);
        f.setBold(false);
        p.setFont(f);
        p.setPen(MUTED);
        p.drawText(QRectF(r.left() + 60, r.bottom() - 92, r.width() - 120, 20), Qt::AlignLeft | Qt::AlignVCenter, steps[step]);
        p.setPen(CYAN);
        p.drawText(QRectF(r.left() + 60, r.bottom() - 92, r.width() - 120, 20), Qt::AlignRight | Qt::AlignVCenter,
                   QString("%1%").arg(int(progress * 100)));

        // progress bar
        QRectF bar(r.left() + 60, r.bottom() - 64, r.width() - 120, 10);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 20));
        p.drawRoundedRect(bar, 5, 5);
        QRectF fill = bar;
        fill.setWidth(bar.width() * progress);
        QLinearGradient g(bar.topLeft(), bar.topRight());
        g.setColorAt(0, CYAN);
        g.setColorAt(0.5, PURPLE);
        g.setColorAt(1, MAGENTA);
        if (fill.width() > 2) {
            QColor halo(124, 108, 255, 60);
            p.setBrush(halo);
            p.drawRoundedRect(fill.adjusted(-3, -4, 3, 4), 8, 8);
            p.setBrush(g);
            p.drawRoundedRect(fill, 5, 5);
        }
        f.setPixelSize(11);
        p.setFont(f);
        p.setPen(QColor(110, 104, 160));
        p.drawText(QRectF(r.left(), r.bottom() - 40, r.width(), 18), Qt::AlignCenter,
                   "Muhammad Ubaid Ullah  -  Umair Shamsher   |   Institute of Space Technology");
    }

private:
    void finish() {
        if (done) return;
        done = true;
        timer->stop();
        if (onFinished) onFinished();
    }

    QTimer *timer;
    double elapsed = 0;
    double progress = 0;
    bool done = false;
};

#endif
