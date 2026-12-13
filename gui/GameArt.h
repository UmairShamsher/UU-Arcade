#ifndef GAMEART_H
#define GAMEART_H

// ---------------------------------------------------------------------
//  Animated preview art for each game (Home carousel, tiles, splash).
//  game: 1 Ball Sort, 2 Tic-Tac-Toe, 3 Neon Snake
// ---------------------------------------------------------------------

#include <QPainter>
#include <QtMath>
#include "Theme.h"

namespace GameArt {

using namespace Theme;

inline void background(QPainter &p, QRectF r, QColor accent, double radius) {
    QLinearGradient bg(r.topLeft(), r.bottomRight());
    bg.setColorAt(0, QColor(24, 20, 58));
    bg.setColorAt(1, QColor(9, 8, 26));
    p.setPen(Qt::NoPen);
    p.setBrush(bg);
    p.drawRoundedRect(r, radius, radius);
    QRadialGradient glow(QPointF(r.center().x(), r.bottom()), r.width() * 0.7);
    QColor a = accent;
    a.setAlpha(70);
    glow.setColorAt(0, a);
    a.setAlpha(0);
    glow.setColorAt(1, a);
    p.setBrush(glow);
    p.drawRoundedRect(r, radius, radius);
    // faint grid
    p.save();
    QPainterPath clip;
    clip.addRoundedRect(r, radius, radius);
    p.setClipPath(clip);
    QColor gl = accent;
    gl.setAlpha(18);
    p.setPen(QPen(gl, 1));
    for (double x = r.left() + 20; x < r.right(); x += 28) p.drawLine(QPointF(x, r.top()), QPointF(x, r.bottom()));
    for (double y = r.top() + 20; y < r.bottom(); y += 28) p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
    p.restore();
    QColor b = accent;
    b.setAlpha(90);
    p.setPen(QPen(b, 1.5));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
}

inline void ballSort(QPainter &p, QRectF r, double phase) {
    double s = qMin(r.width() / 360.0, r.height() / 230.0);
    int tubes = 5;
    double tw = 42 * s, gap = 22 * s, ball = 30 * s;
    double total = tubes * tw + (tubes - 1) * gap;
    double x0 = r.center().x() - total / 2;
    double bottom = r.center().y() + 80 * s;
    int layout[5][4] = { {0,1,0,2}, {1,2,1,0}, {2,0,2,-1}, {-1,-1,-1,-1}, {3,3,3,-1} };
    for (int t = 0; t < tubes; t++) {
        double x = x0 + t * (tw + gap);
        QRectF tube(x, bottom - 4 * (ball + 5 * s) - 14 * s, tw, 4 * (ball + 5 * s) + 14 * s);
        p.setPen(QPen(QColor(150, 140, 230, 150), 2));
        p.setBrush(QColor(255, 255, 255, 14));
        p.drawRoundedRect(tube, tw / 2, tw / 2);
        for (int b = 0; b < 4; b++) {
            if (layout[t][b] < 0) continue;
            QPointF c(x + tw / 2, bottom - 7 * s - ball / 2 - b * (ball + 5 * s));
            drawBall(p, c, ball / 2, ballColor(layout[t][b]));
        }
    }
    // a ball hovering over the empty tube
    double bx = x0 + 3 * (tw + gap) + tw / 2;
    double by = bottom - 4 * (ball + 5 * s) - 40 * s + qSin(phase * 2.2) * 6 * s;
    drawBall(p, QPointF(bx, by), ball / 2, ballColor(4));
}

inline void ticTacToe(QPainter &p, QRectF r, double phase) {
    double size = qMin(r.width(), r.height()) * 0.72;
    QRectF g(r.center().x() - size / 2, r.center().y() - size / 2, size, size);
    double c = size / 3;
    for (int k = 2; k >= 0; k--) {
        QColor col = PURPLE;
        col.setAlpha(k == 0 ? 220 : 40);
        p.setPen(QPen(col, 3 + k * 4, Qt::SolidLine, Qt::RoundCap));
        for (int i = 1; i < 3; i++) {
            p.drawLine(QPointF(g.left() + i * c, g.top() + 6), QPointF(g.left() + i * c, g.bottom() - 6));
            p.drawLine(QPointF(g.left() + 6, g.top() + i * c), QPointF(g.right() - 6, g.top() + i * c));
        }
    }
    const char *cells = "XO  X O X";
    for (int i = 0; i < 9; i++) {
        QRectF cell(g.left() + (i % 3) * c, g.top() + (i / 3) * c, c, c);
        QRectF in = cell.adjusted(c * 0.26, c * 0.26, -c * 0.26, -c * 0.26);
        for (int k = 2; k >= 0; k--) {
            QColor col = cells[i] == 'X' ? CYAN : MAGENTA;
            col.setAlpha(k == 0 ? 255 : 45);
            p.setPen(QPen(col, 4 + k * 4, Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            if (cells[i] == 'X') {
                p.drawLine(in.topLeft(), in.bottomRight());
                p.drawLine(in.topRight(), in.bottomLeft());
            } else if (cells[i] == 'O') {
                p.drawEllipse(in);
            }
        }
    }
    double pulse = 0.5 + 0.5 * qSin(phase * 3);
    QColor lc = LIME;
    lc.setAlpha(int(140 + 115 * pulse));
    p.setPen(QPen(lc, 4 + 2 * pulse, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(g.left() + c / 2, g.top() + c / 2), QPointF(g.right() - c / 2, g.bottom() - c / 2));
}

inline void snake(QPainter &p, QRectF r, double phase) {
    double cell = qMin(r.width() / 16.0, r.height() / 10.0);
    int cols = int(r.width() / cell), rows = int(r.height() / cell);
    double ox = r.left() + (r.width() - cols * cell) / 2, oy = r.top() + (r.height() - rows * cell) / 2;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 61, 242, 35));
    for (int y = 1; y < rows; y++)
        for (int x = 1; x < cols; x++)
            p.drawEllipse(QPointF(ox + x * cell, oy + y * cell), 1.1, 1.1);
    // a snake moving along a rectangle loop
    int pathLen = 2 * (cols - 6) + 2 * (rows - 4);
    int len = 14;
    int head = int(phase * 7) % pathLen;
    for (int i = len - 1; i >= 0; i--) {
        int k = (head - i + pathLen) % pathLen;
        int cx, cy;
        int w = cols - 6, h = rows - 4;
        if (k < w) { cx = 3 + k; cy = 2; }
        else if (k < w + h) { cx = 3 + w; cy = 2 + (k - w); }
        else if (k < 2 * w + h) { cx = 3 + w - (k - w - h); cy = 2 + h; }
        else { cx = 3; cy = 2 + h - (k - 2 * w - h); }
        double t = double(i) / (len - 1);
        QColor col(int(34 + (255 - 34) * t), int(227 + (61 - 227) * t), int(255 + (242 - 255) * t));
        QRectF seg(ox + cx * cell + 2, oy + cy * cell + 2, cell - 4, cell - 4);
        QColor halo = col;
        halo.setAlpha(55);
        p.setBrush(halo);
        p.drawRoundedRect(seg.adjusted(-3, -3, 3, 3), cell * 0.4, cell * 0.4);
        p.setBrush(col);
        p.drawRoundedRect(seg, cell * 0.3, cell * 0.3);
    }
    QPointF food(ox + (cols / 2 + 0.5) * cell, oy + (rows / 2 + 0.5) * cell);
    double pulse = 1 + 0.25 * qSin(phase * 4);
    QRadialGradient fg(food, cell * 1.4 * pulse);
    fg.setColorAt(0, QColor(157, 255, 79, 230));
    fg.setColorAt(0.4, QColor(157, 255, 79, 90));
    fg.setColorAt(1, QColor(157, 255, 79, 0));
    p.setBrush(fg);
    p.drawEllipse(food, cell * 1.4 * pulse, cell * 1.4 * pulse);
    p.setBrush(QColor(225, 255, 200));
    p.drawEllipse(food, cell * 0.25, cell * 0.25);
}

inline void draw(QPainter &p, QRectF r, int game, double phase, double radius = 18) {
    background(p, r, gameColor(game), radius);
    QRectF in = r.adjusted(10, 10, -10, -10);
    if (game == 1) ballSort(p, in, phase);
    else if (game == 2) ticTacToe(p, in, phase);
    else snake(p, in, phase);
}

} // namespace GameArt

#endif
