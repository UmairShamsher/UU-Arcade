#ifndef EFFECTS_H
#define EFFECTS_H

// ---------------------------------------------------------------------
//  Visual effects only (particles, confetti). No game data lives here.
// ---------------------------------------------------------------------

#include <QPainter>
#include <QRandomGenerator>
#include <QtMath>
#include "Theme.h"

struct Particle {
    double x, y, vx, vy;
    double life, maxLife;
    double size, angle, spin;
    QColor color;
    int shape;          // 0 = glowing dot, 1 = confetti strip
};

const int MAX_PARTICLES = 500;

class ParticleSystem {
public:
    int count() const { return n; }
    bool isActive() const { return n > 0; }
    void clear() { n = 0; }

    // explosion of glowing dots from one point
    void burst(QPointF at, QColor color, int amount, double speed = 4.0, double life = 0.8) {
        for (int i = 0; i < amount && n < MAX_PARTICLES; i++) {
            double a = rnd() * 2 * Theme::PI;
            double s = speed * (0.35 + rnd() * 0.9);
            Particle &q = p[n++];
            q.x = at.x(); q.y = at.y();
            q.vx = qCos(a) * s; q.vy = qSin(a) * s - 1.0;
            q.life = q.maxLife = life * (0.6 + rnd() * 0.6);
            q.size = 2 + rnd() * 3.5;
            q.angle = 0; q.spin = 0;
            q.color = (rnd() < 0.25) ? QColor(255, 255, 255) : color;
            q.shape = 0;
        }
    }

    // confetti falling across an area
    void confetti(QRectF area, int amount) {
        QColor cols[6] = { Theme::CYAN, Theme::MAGENTA, Theme::LIME, Theme::YELLOW, Theme::ORANGE, Theme::PURPLE };
        for (int i = 0; i < amount && n < MAX_PARTICLES; i++) {
            Particle &q = p[n++];
            q.x = area.left() + rnd() * area.width();
            q.y = area.top() - rnd() * area.height() * 0.4;
            q.vx = (rnd() - 0.5) * 3.0;
            q.vy = 1.5 + rnd() * 3.0;
            q.life = q.maxLife = 2.2 + rnd() * 1.4;
            q.size = 5 + rnd() * 6;
            q.angle = rnd() * 360;
            q.spin = (rnd() - 0.5) * 14;
            q.color = cols[QRandomGenerator::global()->bounded(6)];
            q.shape = 1;
        }
    }

    // dt in seconds
    void update(double dt) {
        double f = dt * 60.0;
        int i = 0;
        while (i < n) {
            Particle &q = p[i];
            q.x += q.vx * f;
            q.y += q.vy * f;
            if (q.shape == 0) { q.vy += 0.12 * f; q.vx *= 0.985; }
            else { q.vy += 0.03 * f; q.vx += qSin(q.y * 0.05) * 0.05; }
            q.angle += q.spin * f;
            q.life -= dt;
            if (q.life <= 0) p[i] = p[--n];     // remove: swap with the last particle
            else i++;
        }
    }

    void draw(QPainter &painter) {
        painter.save();
        painter.setPen(Qt::NoPen);
        for (int i = 0; i < n; i++) {
            Particle &q = p[i];
            double a = q.life / q.maxLife;
            QColor c = q.color;
            if (q.shape == 0) {
                QColor halo = c;
                halo.setAlphaF(0.25 * a);
                painter.setBrush(halo);
                painter.drawEllipse(QPointF(q.x, q.y), q.size * 2.2, q.size * 2.2);
                c.setAlphaF(a);
                painter.setBrush(c);
                painter.drawEllipse(QPointF(q.x, q.y), q.size, q.size);
            } else {
                c.setAlphaF(qMin(1.0, a * 1.5));
                painter.save();
                painter.translate(q.x, q.y);
                painter.rotate(q.angle);
                painter.setBrush(c);
                painter.drawRect(QRectF(-q.size / 2, -q.size / 4, q.size, q.size / 2));
                painter.restore();
            }
        }
        painter.restore();
    }

private:
    static double rnd() { return QRandomGenerator::global()->generateDouble(); }
    Particle p[MAX_PARTICLES];
    int n = 0;
};

#endif
