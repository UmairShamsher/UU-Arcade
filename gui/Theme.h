#ifndef THEME_H
#define THEME_H

// ---------------------------------------------------------------------
//  Theme: colours, the global style sheet and small GUI helpers.
//  (GUI only - no data structure code lives here.)
// ---------------------------------------------------------------------

#include <QColor>
#include <QString>
#include <QFont>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QGraphicsDropShadowEffect>
#include <QCryptographicHash>
#include <QtGlobal>
#include <QtMath>

namespace Theme {

// ---------- colours ----------
const QColor BG        (8, 7, 24);
const QColor PANEL     (21, 18, 46);
const QColor PANEL2    (31, 27, 64);
const QColor BORDER    (52, 46, 100);
const QColor TEXT      (236, 234, 255);
const QColor MUTED     (146, 141, 190);
const QColor CYAN      (34, 227, 255);
const QColor MAGENTA   (255, 61, 242);
const QColor LIME      (157, 255, 79);
const QColor YELLOW    (255, 210, 63);
const QColor ORANGE    (255, 159, 67);
const QColor RED       (255, 77, 109);
const QColor PURPLE    (139, 92, 246);
const QColor BLUE      (77, 124, 255);

const double PI = 3.14159265358979323846;

// accent colour of every game / page
inline QColor gameColor(int page) {
    switch (page) {
    case 1: return YELLOW;     // Ball Sort
    case 2: return LIME;       // Tic-Tac-Toe
    case 3: return MAGENTA;    // Neon Snake
    default: return CYAN;
    }
}

// Ball Sort colours (index = colour number stored in the stack)
inline QColor ballColor(int c) {
    switch (c) {
    case 0: return QColor(255, 77, 109);   // red
    case 1: return QColor(34, 227, 255);   // cyan
    case 2: return QColor(157, 255, 79);   // lime
    case 3: return QColor(255, 210, 63);   // yellow
    case 4: return QColor(167, 139, 250);  // violet
    case 5: return QColor(255, 159, 67);   // orange
    case 6: return QColor(255, 110, 199);  // pink
    default: return QColor(200, 200, 200);
    }
}

// ---------- global style sheet ----------
inline QString styleSheet() {
    return QString(R"(
QWidget { color: #eceaff; }
QFrame#Sidebar { background: rgba(10, 8, 28, 235); border-right: 1px solid rgba(124, 112, 255, 40); }
QFrame#Card { background: rgba(20, 17, 46, 215); border: 1px solid rgba(124, 112, 255, 46); border-radius: 18px; }
QFrame#InnerCard { background: rgba(9, 8, 26, 175); border: 1px solid rgba(124, 112, 255, 34); border-radius: 12px; }
QFrame#UserChip { background: rgba(34, 227, 255, 18); border: 1px solid rgba(34, 227, 255, 60); border-radius: 14px; }

QLabel { background: transparent; }
QLabel#H1 { font-size: 28px; font-weight: 800; color: #ffffff; }
QLabel#H2 { font-size: 18px; font-weight: 800; color: #ffffff; }
QLabel#Eyebrow { font-size: 11px; font-weight: 800; color: #22e3ff; }
QLabel#Muted { color: #928dbe; }
QLabel#Section { color: #7c76b4; font-size: 11px; font-weight: 800; }
QLabel#Chip { background: rgba(31, 27, 64, 200); border: 1px solid rgba(124, 112, 255, 70); border-radius: 11px; padding: 4px 12px; color: #c4c0f0; font-size: 12px; }
QLabel#StatValue { font-size: 28px; font-weight: 800; color: #ffffff; }
QLabel#Code { font-family: Consolas, "Cascadia Mono", "DejaVu Sans Mono", monospace; font-size: 12px; color: #d4d0ff; background: rgba(6, 5, 18, 200); border: 1px solid rgba(124, 112, 255, 40); border-radius: 12px; padding: 12px; }

QLineEdit, QComboBox {
    background: rgba(8, 7, 24, 200); border: 1px solid rgba(124, 112, 255, 70); border-radius: 11px;
    padding: 10px 13px; color: #ffffff; selection-background-color: #8b5cf6; font-size: 13px;
}
QLineEdit:hover, QComboBox:hover { border: 1px solid rgba(34, 227, 255, 120); }
QLineEdit:focus, QComboBox:focus { border: 1px solid #22e3ff; background: rgba(10, 9, 32, 230); }
QLineEdit:disabled { color: #6f6a9e; }
QComboBox::drop-down { border: none; width: 28px; }
QComboBox QAbstractItemView { background: #15123a; border: 1px solid #3a3480; color: #eceaff;
    selection-background-color: #8b5cf6; outline: none; padding: 4px; }

QPushButton {
    background: rgba(31, 27, 64, 220); border: 1px solid rgba(124, 112, 255, 80); border-radius: 11px;
    padding: 9px 16px; font-weight: 700; color: #eceaff; font-size: 13px;
}
QPushButton:hover { border-color: #22e3ff; color: #ffffff; background: rgba(40, 35, 84, 235); }
QPushButton:pressed { background: rgba(55, 48, 110, 240); }
QPushButton:disabled { color: #57527e; border-color: rgba(124, 112, 255, 30); background: rgba(20, 17, 46, 160); }
QPushButton[kind="primary"] {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #22e3ff, stop:0.55 #7c6cff, stop:1 #ff3df2);
    color: #07061a; border: none; font-weight: 900;
}
QPushButton[kind="primary"]:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7ff3ff, stop:0.55 #a596ff, stop:1 #ff7ff6);
}
QPushButton[kind="primary"]:disabled { background: rgba(40, 35, 84, 200); color: #57527e; }
QPushButton[kind="danger"] { background: rgba(255, 77, 109, 18); border: 1px solid #ff4d6d; color: #ff8fa3; }
QPushButton[kind="danger"]:hover { background: #ff4d6d; color: #07061a; }
QPushButton[kind="round"] { border-radius: 23px; padding: 0px; font-size: 18px; font-weight: 900; }
QPushButton[kind="seg"] { border-radius: 10px; padding: 8px 14px; background: transparent; border: 1px solid transparent; color: #928dbe; }
QPushButton[kind="seg"]:checked { background: rgba(34, 227, 255, 30); border: 1px solid rgba(34, 227, 255, 120); color: #22e3ff; }
QPushButton[kind="seg"]:hover { color: #ffffff; }
QPushButton[kind="key"] { font-size: 20px; font-weight: 900; border-radius: 14px; padding: 6px; }

QTableWidget {
    background: rgba(8, 7, 24, 170); border: 1px solid rgba(124, 112, 255, 40); border-radius: 14px;
    gridline-color: rgba(124, 112, 255, 22); selection-background-color: rgba(139, 92, 246, 120);
    selection-color: #ffffff; alternate-background-color: rgba(124, 112, 255, 12); outline: none;
}
QTableWidget::item { padding: 6px; }
QHeaderView { background: transparent; }
QHeaderView::section {
    background: rgba(31, 27, 64, 230); color: #a9a4dc; border: none; border-bottom: 1px solid rgba(124, 112, 255, 60);
    padding: 9px 6px; font-weight: 800; font-size: 12px;
}
QTableCornerButton::section { background: rgba(31, 27, 64, 230); border: none; }

QTextBrowser#OpLog {
    background: rgba(5, 4, 16, 210); border: 1px solid rgba(124, 112, 255, 34); border-radius: 12px; padding: 4px 6px;
    font-family: Consolas, "Cascadia Mono", "DejaVu Sans Mono", monospace; font-size: 12px;
}

QScrollArea { background: transparent; border: none; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 3px; }
QScrollBar::handle:vertical { background: rgba(124, 112, 255, 90); border-radius: 4px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: rgba(34, 227, 255, 150); }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 3px; }
QScrollBar::handle:horizontal { background: rgba(124, 112, 255, 90); border-radius: 4px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QToolTip { background: #15123a; color: #eceaff; border: 1px solid #22e3ff; padding: 6px; border-radius: 6px; }
QMessageBox { background: #15123a; }
QMessageBox QLabel { color: #eceaff; font-size: 13px; }
QMessageBox QPushButton { min-width: 80px; }
)");
}

// ---------- small helpers ----------

// mouse position (works in Qt 5 and Qt 6)
inline QPoint eventPos(QMouseEvent *e) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return e->position().toPoint();
#else
    return e->pos();
#endif
}

// passwords are never stored as plain text
inline QString hashPassword(const QString &plain) {
    return QString(QCryptographicHash::hash(plain.toUtf8(), QCryptographicHash::Sha256).toHex());
}

inline QFrame* makeCard(QWidget *parent = nullptr, const char *name = "Card") {
    QFrame *f = new QFrame(parent);
    f->setObjectName(name);
    return f;
}

inline QLabel* makeLabel(const QString &text, const char *name = "", QWidget *parent = nullptr) {
    QLabel *l = new QLabel(text, parent);
    if (name[0] != '\0') l->setObjectName(name);
    return l;
}

// soft neon glow behind a widget
inline void addGlow(QWidget *w, QColor color, int blur = 28) {
    QGraphicsDropShadowEffect *g = new QGraphicsDropShadowEffect(w);
    color.setAlpha(150);
    g->setColor(color);
    g->setBlurRadius(blur);
    g->setOffset(0, 0);
    w->setGraphicsEffect(g);
}

inline QPushButton* makeButton(const QString &text, const char *kind = "", QWidget *parent = nullptr) {
    QPushButton *b = new QPushButton(text, parent);
    if (kind[0] != '\0') b->setProperty("kind", kind);
    b->setCursor(Qt::PointingHandCursor);
    if (QString(kind) == "primary") addGlow(b, QColor(124, 108, 255), 26);
    return b;
}

// Simple painted icons (no image files needed)
// 0 home, 1 balls, 2 grid, 3 snake, 4 players, 5 history, 6 nodes,
// 7 logout, 8 power, 9 calculator, 10 trophy
inline QIcon makeIcon(int type, QColor color) {
    QPixmap pm(40, 40);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(color, 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    switch (type) {
    case 0: { // home
        QPainterPath path;
        path.moveTo(7, 19); path.lineTo(20, 8); path.lineTo(33, 19);
        p.drawPath(path);
        p.drawRoundedRect(QRectF(11, 18, 18, 15), 3, 3);
        break; }
    case 1: // balls
        p.setBrush(color);
        p.drawEllipse(QRectF(6, 21, 11, 11));
        p.drawEllipse(QRectF(23, 21, 11, 11));
        p.drawEllipse(QRectF(14.5, 7, 11, 11));
        break;
    case 2: // grid
        p.drawLine(15, 7, 15, 33); p.drawLine(25, 7, 25, 33);
        p.drawLine(7, 15, 33, 15); p.drawLine(7, 25, 33, 25);
        break;
    case 3: { // snake
        QPainterPath path;
        path.moveTo(6, 30);
        path.cubicTo(14, 30, 12, 20, 20, 20);
        path.cubicTo(28, 20, 26, 10, 34, 10);
        p.drawPath(path);
        p.setBrush(color);
        p.drawEllipse(QPointF(34, 10), 3.5, 3.5);
        break; }
    case 4: // players
        p.drawEllipse(QRectF(14, 6, 12, 12));
        p.drawArc(QRectF(8, 21, 24, 20), 0, 180 * 16);
        break;
    case 5: // history (clock)
        p.drawEllipse(QRectF(7, 7, 26, 26));
        p.drawLine(20, 12, 20, 20); p.drawLine(20, 20, 26, 24);
        break;
    case 6: // nodes
        p.drawRoundedRect(QRectF(4, 14, 10, 12), 2, 2);
        p.drawRoundedRect(QRectF(26, 14, 10, 12), 2, 2);
        p.drawLine(14, 20, 26, 20);
        p.drawLine(22, 16, 26, 20); p.drawLine(22, 24, 26, 20);
        break;
    case 7: // logout
        p.drawLine(16, 20, 33, 20); p.drawLine(28, 15, 33, 20); p.drawLine(28, 25, 33, 20);
        p.drawLine(8, 8, 8, 32); p.drawLine(8, 8, 18, 8); p.drawLine(8, 32, 18, 32);
        break;
    case 8: // power
        p.drawArc(QRectF(8, 9, 24, 24), 120 * 16, 300 * 16);
        p.drawLine(20, 6, 20, 19);
        break;
    case 9: // calculator (+ - x =)
        p.drawRoundedRect(QRectF(7, 6, 26, 28), 5, 5);
        p.drawLine(13, 15, 19, 15); p.drawLine(16, 12, 16, 18);
        p.drawLine(22, 15, 28, 15);
        p.drawLine(13, 23, 19, 29); p.drawLine(19, 23, 13, 29);
        p.drawLine(22, 24, 28, 24); p.drawLine(22, 28, 28, 28);
        break;
    case 10: { // trophy
        QPainterPath cup;
        cup.moveTo(12, 8); cup.lineTo(28, 8); cup.lineTo(27, 18);
        cup.quadTo(20, 26, 13, 18); cup.closeSubpath();
        p.drawPath(cup);
        p.drawArc(QRectF(5, 9, 9, 9), 90 * 16, 180 * 16);
        p.drawArc(QRectF(26, 9, 9, 9), -90 * 16, 180 * 16);
        p.drawLine(20, 23, 20, 29);
        p.drawLine(13, 32, 27, 32);
        break; }
    }
    p.end();
    return QIcon(pm);
}

// round avatar with the player's first letter
inline QPixmap makeAvatar(const QString &name, int size) {
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient g(0, 0, size, size);
    g.setColorAt(0, CYAN);
    g.setColorAt(0.5, PURPLE);
    g.setColorAt(1, MAGENTA);
    p.setBrush(g);
    p.setPen(Qt::NoPen);
    p.drawEllipse(0, 0, size, size);
    p.setBrush(QColor(12, 10, 32));
    double inset = size * 0.07;
    p.drawEllipse(QRectF(inset, inset, size - 2 * inset, size - 2 * inset));
    QFont f;
    f.setPixelSize(int(size * 0.46));
    f.setBold(true);
    p.setFont(f);
    p.setPen(CYAN);
    QString letter = name.isEmpty() ? "?" : name.left(1).toUpper();
    p.drawText(QRect(0, 0, size, size), Qt::AlignCenter, letter);
    p.end();
    return pm;
}

// Glowing text (used for big neon titles)
inline void drawGlowText(QPainter &p, const QRectF &r, int flags, const QString &text, QColor color) {
    for (int i = 4; i >= 1; i--) {
        QColor c = color;
        c.setAlpha(26);
        p.setPen(c);
        p.drawText(r.translated(-i, 0), flags, text);
        p.drawText(r.translated(i, 0), flags, text);
        p.drawText(r.translated(0, -i), flags, text);
        p.drawText(r.translated(0, i), flags, text);
    }
    p.setPen(color);
    p.drawText(r, flags, text);
}

// Rounded rectangle with a neon glow around it
inline void drawGlowRect(QPainter &p, const QRectF &r, double radius, QColor color, double width = 2) {
    for (int k = 3; k >= 1; k--) {
        QColor c = color;
        c.setAlpha(22);
        p.setPen(QPen(c, width + k * 5));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r, radius, radius);
    }
    p.setPen(QPen(color, width));
    p.drawRoundedRect(r, radius, radius);
}

// Shiny 3D ball with a glow (Ball Sort, art)
inline void drawBall(QPainter &p, QPointF c, double rad, QColor col) {
    QColor halo = col;
    halo.setAlpha(70);
    QRadialGradient hg(c, rad * 1.8);
    hg.setColorAt(0, halo);
    halo.setAlpha(0);
    hg.setColorAt(1, halo);
    p.setPen(Qt::NoPen);
    p.setBrush(hg);
    p.drawEllipse(c, rad * 1.8, rad * 1.8);
    QRadialGradient g(c - QPointF(rad * 0.35, rad * 0.4), rad * 1.35);
    g.setColorAt(0, col.lighter(175));
    g.setColorAt(0.45, col);
    g.setColorAt(1, col.darker(185));
    p.setBrush(g);
    p.drawEllipse(c, rad, rad);
    p.setBrush(QColor(255, 255, 255, 120));
    p.drawEllipse(c - QPointF(rad * 0.35, rad * 0.42), rad * 0.24, rad * 0.16);
}

} // namespace Theme

#endif
