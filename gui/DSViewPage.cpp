#include "DSViewPage.h"
#include "MainWindow.h"
#include "BallSortPage.h"
#include "TicTacToePage.h"
#include "SnakePage.h"

#include <QScrollBar>

using namespace Theme;

enum { MODE_SINGLY = 0, MODE_CIRCULAR, MODE_STACK, MODE_QUEUE, MODE_CQUEUE, MODE_DEQUE };

static const QColor PINK(255, 110, 199);
static const QColor CORAL(255, 130, 90);

// ---------------------------------------------------------------------
//  Canvas that draws the structures by following their pointers
// ---------------------------------------------------------------------
class DSCanvas : public QWidget {
public:
    explicit DSCanvas(MainWindow *m) : main(m) {}
    int mode = MODE_SINGLY;
    int viewWidth = 900;

    void rebuild() {
        int h = 420;
        if (mode == MODE_SINGLY) h = rowsHeight(main->players.countNodes(), 170, 74, 56) + 90;
        if (mode == MODE_CIRCULAR) h = 440;
        if (mode == MODE_STACK) h = 600;
        if (mode == MODE_QUEUE) h = 260;
        if (mode == MODE_CQUEUE) h = 430;
        if (mode == MODE_DEQUE) h = rowsHeight(qMin(30, main->snakePage()->body()->size()), 120, 50, 50) + 120;
        setMinimumSize(viewWidth, h);
        resize(viewWidth, h);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        switch (mode) {
        case MODE_SINGLY: drawSingly(p); break;
        case MODE_CIRCULAR: drawCircular(p); break;
        case MODE_STACK: drawStacks(p); break;
        case MODE_QUEUE: drawQueue(p); break;
        case MODE_CQUEUE: drawCircularQueue(p); break;
        case MODE_DEQUE: drawDeque(p); break;
        }
    }

private:
    MainWindow *main;

    // ---------- layout helpers ----------
    int perRow(double nodeW, double gapX) {
        int k = int((width() - 60 + gapX) / (nodeW + gapX));
        return k < 1 ? 1 : k;
    }
    int rowsHeight(int n, double nodeW, double nodeH, double gapY) {
        int k = int((viewWidth - 60 + 56) / (nodeW + 56));
        if (k < 1) k = 1;
        int rows = n == 0 ? 1 : (n + k - 1) / k;
        return int(rows * (nodeH + gapY));
    }
    QRectF slot(int i, double nodeW, double nodeH, double gapX, double gapY, double top) {
        int k = perRow(nodeW, gapX);
        return QRectF(30 + (i % k) * (nodeW + gapX), top + (i / k) * (nodeH + gapY), nodeW, nodeH);
    }

    void title(QPainter &p, double x, double y, const QString &text, QColor col, const QString &sub) {
        QFont f;
        f.setPixelSize(15);
        f.setBold(true);
        p.setFont(f);
        p.setPen(col);
        p.drawText(QPointF(x, y), text);
        QFontMetrics fm(f);
        f.setBold(false);
        f.setPixelSize(12);
        p.setFont(f);
        p.setPen(MUTED);
        p.drawText(QPointF(x + fm.horizontalAdvance(text) + 14, y), sub);
    }
    void title(QPainter &p, double y, const QString &text, QColor col, const QString &sub) { title(p, 30, y, text, col, sub); }

    void arrowHead(QPainter &p, QPointF tip, QPointF from, QColor col) {
        QPointF d = tip - from;
        double len = qSqrt(d.x() * d.x() + d.y() * d.y());
        if (len < 0.01) return;
        d /= len;
        QPointF perp(-d.y(), d.x());
        QPolygonF head;
        head << tip << tip - d * 10 + perp * 5 << tip - d * 10 - perp * 5;
        p.setPen(Qt::NoPen);
        p.setBrush(col);
        p.drawPolygon(head);
    }

    // arrow from node a to node b at height offset dy (wraps to the next row if needed)
    void link(QPainter &p, QRectF a, QRectF b, double dy, QColor col, bool reverse = false) {
        QPolygonF pts;
        double ya = a.center().y() + dy, yb = b.center().y() + dy;
        if (qAbs(a.top() - b.top()) < 1) {
            pts << QPointF(a.right(), ya) << QPointF(b.left(), yb);
        } else {
            double midY = a.bottom() + (b.top() - a.bottom()) / 2 + dy * 0.4;
            pts << QPointF(a.right(), ya) << QPointF(a.right() + 18, ya) << QPointF(a.right() + 18, midY)
                << QPointF(b.left() - 18, midY) << QPointF(b.left() - 18, yb) << QPointF(b.left(), yb);
        }
        if (reverse) {
            QPolygonF r;
            for (int i = pts.size() - 1; i >= 0; i--) r << pts[i];
            pts = r;
        }
        p.setPen(QPen(col, 2));
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(pts);
        arrowHead(p, pts.last(), pts[pts.size() - 2], col);
    }

    // node made of cells (cells listed in pointerCellA / B are drawn as pointer dots)
    void node(QPainter &p, QRectF r, const QStringList &cells, const QList<double> &weights,
              QColor accent, bool highlight, int pointerCellA = -1, int pointerCellB = -1) {
        if (highlight) drawGlowRect(p, r, 10, accent, 2);
        p.setPen(QPen(highlight ? accent : QColor(80, 72, 140), 2));
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        g.setColorAt(0, QColor(30, 26, 64));
        g.setColorAt(1, QColor(16, 14, 38));
        p.setBrush(g);
        p.drawRoundedRect(r, 10, 10);
        double total = 0;
        for (int i = 0; i < weights.size(); i++) total += weights[i];
        double x = r.left();
        QFont f;
        for (int i = 0; i < cells.size(); i++) {
            double w = r.width() * weights[i] / total;
            QRectF c(x, r.top(), w, r.height());
            if (i > 0) {
                p.setPen(QPen(QColor(80, 72, 140), 1));
                p.drawLine(QPointF(x, r.top() + 6), QPointF(x, r.bottom() - 6));
            }
            if (i == pointerCellA || i == pointerCellB) {
                p.setPen(Qt::NoPen);
                p.setBrush(accent);
                p.drawEllipse(c.center(), 4, 4);
            } else {
                QStringList lines = cells[i].split('\n');
                f.setPixelSize(lines.size() > 1 ? 11 : 12);
                f.setBold(true);
                p.setFont(f);
                double lh = r.height() / (lines.size() + 1);
                for (int k = 0; k < lines.size(); k++) {
                    p.setPen(k == 0 ? TEXT : MUTED);
                    if (k == 1) {
                        f.setBold(false);
                        p.setFont(f);
                    }
                    QFontMetrics fm(f);
                    QString t = fm.elidedText(lines[k], Qt::ElideRight, int(w - 8));
                    p.drawText(QRectF(c.left() + 4, r.top() + lh * (k + 0.5), w - 8, lh), Qt::AlignCenter, t);
                }
            }
            x += w;
        }
    }

    void tag(QPainter &p, QPointF tip, const QString &text, QColor col, bool above = true) {
        QFont f;
        f.setPixelSize(11);
        f.setBold(true);
        p.setFont(f);
        QFontMetrics fm(f);
        double w = fm.horizontalAdvance(text) + 14;
        QRectF r = above ? QRectF(tip.x() - w / 2, tip.y() - 34, w, 20)
                         : QRectF(tip.x() - w / 2, tip.y() + 14, w, 20);
        p.setPen(QPen(col, 1.5));
        p.setBrush(QColor(col.red(), col.green(), col.blue(), 40));
        p.drawRoundedRect(r, 6, 6);
        p.setPen(col);
        p.drawText(r, Qt::AlignCenter, text);
        QPointF from = above ? QPointF(tip.x(), r.bottom()) : QPointF(tip.x(), r.top());
        p.setPen(QPen(col, 1.5));
        p.drawLine(from, tip + QPointF(0, above ? -3 : 3));
        arrowHead(p, tip, from, col);
    }

    void nullBox(QPainter &p, QPointF leftMid) {
        QRectF r(leftMid.x(), leftMid.y() - 14, 52, 28);
        p.setPen(QPen(RED, 1.5, Qt::DashLine));
        p.setBrush(QColor(255, 77, 109, 25));
        p.drawRoundedRect(r, 6, 6);
        QFont f;
        f.setPixelSize(11);
        f.setBold(true);
        p.setFont(f);
        p.setPen(RED);
        p.drawText(r, Qt::AlignCenter, "NULL");
    }

    void emptyText(QPainter &p, double y, const QString &text, double x = 30) {
        QFont f;
        f.setPixelSize(13);
        p.setFont(f);
        p.setPen(MUTED);
        p.drawText(QPointF(x, y), text);
    }

    void endArrowToNull(QPainter &p, QRectF last, QColor col) {
        QPointF end(last.right(), last.center().y());
        p.setPen(QPen(col, 2));
        p.drawLine(end, end + QPointF(22, 0));
        arrowHead(p, end + QPointF(24, 0), end, col);
        nullBox(p, end + QPointF(26, 0));
    }

    // ================= SINGLY: players =================
    void drawSingly(QPainter &p) {
        title(p, 28, "PlayerList  (singly linked list)", CYAN, "head -> [id | name | next] -> ... -> NULL");
        double W = 170, H = 74, GX = 56, GY = 56, top = 76;
        PlayerNode *temp = main->players.getHead();
        if (temp == NULL) { emptyText(p, 96, "head = NULL  (the list is empty)"); return; }
        int i = 0;
        QRectF prev;
        while (temp != NULL) {
            QRectF r = slot(i, W, H, GX, GY, top);
            if (i > 0) link(p, prev, r, 0, CYAN);
            bool me = (temp == main->currentUser);
            node(p, r, { QString::number(temp->id) + "\nid",
                         QString::fromStdString(temp->name).section(' ', 0, 0) + "\n" + QString("%1 pts").arg(PlayerList::points(temp)),
                         "" },
                 { 1.1, 1.5, 0.5 }, me ? LIME : CYAN, me, 2);
            if (i == 0) tag(p, QPointF(r.center().x(), r.top()), "head", CYAN);
            if (me) tag(p, QPointF(r.center().x(), r.bottom()), "currentUser", LIME, false);
            prev = r;
            temp = temp->next;
            i++;
        }
        endArrowToNull(p, prev, CYAN);
    }

    // ================= CIRCULAR =================
    void ring(QPainter &p, QPointF centre, double rx, double ry, int n, const QStringList &labels,
              int currentIdx, QColor col, const QString &emptyMsg) {
        if (n == 0) {
            QFont f;
            f.setPixelSize(13);
            p.setFont(f);
            p.setPen(MUTED);
            p.drawText(QRectF(centre.x() - 160, centre.y() - 24, 320, 48), Qt::AlignCenter, emptyMsg);
            return;
        }
        QPointF pos[16];
        for (int i = 0; i < n && i < 16; i++) {
            double ang = -PI / 2 + i * 2 * PI / n;
            if (n == 2) ang = PI + i * PI;
            pos[i] = centre + QPointF(rx * qCos(ang), ry * qSin(ang));
        }
        p.setPen(QPen(QColor(col.red(), col.green(), col.blue(), 40), 1, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(centre, rx, ry);
        for (int i = 0; i < n; i++) {
            QPointF a = pos[i], b = pos[(i + 1) % n];
            QPointF mid = (a + b) / 2;
            QPointF out = mid - centre;
            double len = qSqrt(out.x() * out.x() + out.y() * out.y());
            if (len < 1) { out = QPointF(0, i == 0 ? -1 : 1); len = 1; }
            QPointF ctrl = mid + out / len * 55;
            QPointF da = ctrl - a, db = ctrl - b;
            double la = qSqrt(da.x() * da.x() + da.y() * da.y()), lb = qSqrt(db.x() * db.x() + db.y() * db.y());
            QPointF s = a + da / la * 46, e = b + db / lb * 50;
            QPainterPath path(s);
            path.quadTo(ctrl, e);
            bool closing = (i == n - 1);
            QColor c = closing ? LIME : QColor(143, 139, 184);
            p.setPen(QPen(c, 2, closing ? Qt::DashLine : Qt::SolidLine));
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
            arrowHead(p, e, path.pointAtPercent(0.9), c);
            if (closing) {
                QFont f;
                f.setPixelSize(11);
                f.setBold(true);
                p.setFont(f);
                p.setPen(LIME);
                p.drawText(QRectF(ctrl.x() - 80, ctrl.y() - 8 + (out.y() >= 0 ? 10 : -14), 160, 16), Qt::AlignCenter, "last->next = head");
            }
        }
        for (int i = 0; i < n; i++) {
            QRectF r(pos[i].x() - 66, pos[i].y() - 26, 132, 52);
            node(p, r, { labels[i] }, { 1.0 }, col, i == currentIdx);
            if (i == 0) tag(p, QPointF(r.center().x(), r.top()), "head", col);
            if (i == currentIdx) tag(p, QPointF(r.center().x(), r.bottom()), "current", LIME, false);
        }
    }

    void drawCircular(QPainter &p) {
        double half = width() / 2.0;
        title(p, 28, "TurnList  (circular)", LIME, "Tic-Tac-Toe turns");
        TurnList *turns = main->ticTacToePage()->turnList();
        QStringList tl;
        int cur = -1;
        TurnNode *t = turns->getHead();
        int n = turns->countNodes();
        for (int i = 0; i < n; i++) {
            tl << QString("%1\n%2").arg(QChar(t->symbol)).arg(QString::fromStdString(t->playerName));
            if (t == turns->getCurrent()) cur = i;
            t = t->next;
        }
        ring(p, QPointF(half / 2 + 10, 240), qMin(half / 2 - 90, 150.0), 90, n, tl, cur, LIME,
             "head = NULL\nStart a Tic-Tac-Toe match to build the ring");
        title(p, half + 10, 28, "GameCarousel  (circular)", YELLOW, "Home featured cards");
        QStringList gl;
        GameCardNode *g = main->carousel.getHead();
        int gn = main->carousel.countNodes();
        int gcur = -1;
        for (int i = 0; i < gn; i++) {
            gl << QString::fromStdString(g->title) + QString("\npage %1").arg(g->pageIndex);
            if (g == main->carousel.getCurrent()) gcur = i;
            g = g->next;
        }
        ring(p, QPointF(half + half / 2, 245), qMin(half / 2 - 90, 170.0), 125, gn, gl, gcur, YELLOW, "empty");
    }

    // ================= STACKS =================
    void verticalStack(QPainter &p, double x, double top, const QString &name, MoveNode *topNode,
                       int size, QColor col, int style) {
        QFont f;
        f.setPixelSize(13);
        f.setBold(true);
        p.setFont(f);
        p.setPen(col);
        p.drawText(QPointF(x, top), name);
        f.setPixelSize(11);
        f.setBold(false);
        p.setFont(f);
        p.setPen(MUTED);
        p.drawText(QPointF(x, top + 16), QString("size = %1").arg(size));
        double y = top + 52;
        MoveNode *temp = topNode;
        int k = 0;
        QRectF prev;
        while (temp != NULL && k < 6) {
            QRectF r(x, y + k * 48, 150, 34);
            QString text;
            if (style == 0) text = QString("T%1  ->  T%2").arg(temp->from + 1).arg(temp->to + 1);
            if (style == 1) text = QString("cell %1  '%2'").arg(temp->from + 1).arg(QChar(char(temp->to)));
            node(p, r, { text, "" }, { 3, 0.6 }, col, k == 0, 1);
            if (k == 0) tag(p, QPointF(r.center().x(), r.top()), "top", col);
            if (k > 0) {
                p.setPen(QPen(col, 2));
                p.drawLine(QPointF(prev.right() - 14, prev.center().y()), QPointF(prev.right() - 14, r.top() + 2));
                arrowHead(p, QPointF(prev.right() - 14, r.top()), QPointF(prev.right() - 14, prev.bottom()), col);
            }
            prev = r;
            temp = temp->next;
            k++;
        }
        if (k == 0) {
            tag(p, QPointF(x + 26, y), "top", col);
            nullBox(p, QPointF(x, y + 14));
            return;
        }
        double ny = prev.bottom() + 16;
        if (temp != NULL) {
            p.setPen(MUTED);
            p.drawText(QPointF(x, ny + 4), QString("... %1 more").arg(size - 6));
            ny += 18;
        }
        p.setPen(QPen(col, 2));
        p.drawLine(QPointF(prev.right() - 14, prev.center().y()), QPointF(prev.right() - 14, ny));
        nullBox(p, QPointF(prev.right() - 40, ny + 14));
    }

    void drawStacks(QPainter &p) {
        title(p, 28, "Ball Sort tubes  (array stacks, capacity 4)", YELLOW, "arr[0] = bottom, arr[top] = top, top = -1 means empty");
        BallSortPage *bs = main->ballSortPage();
        int n = bs->tubeCount();
        double cw = 52, ch = 32, gx = 26;
        double x0 = 30, base = 70 + 4 * 32;
        for (int t = 0; t < n; t++) {
            TubeStack *s = bs->tube(t);
            double x = x0 + t * (cw + gx);
            for (int i = 0; i < s->getCapacity(); i++) {
                QRectF c(x, base - (i + 1) * ch, cw, ch);
                int colour = s->getAt(i);
                p.setPen(QPen(QColor(80, 72, 140), 1.5));
                p.setBrush(colour >= 0 ? ballColor(colour).darker(170) : QColor(14, 12, 32));
                p.drawRect(c);
                QFont f;
                f.setPixelSize(10);
                p.setFont(f);
                p.setPen(colour >= 0 ? QColor(255, 255, 255) : QColor(80, 72, 140));
                p.drawText(c.adjusted(4, 2, -4, -2), Qt::AlignLeft | Qt::AlignTop, QString("[%1]").arg(i));
                if (colour >= 0) drawBall(p, c.center() + QPointF(9, 2), 8, ballColor(colour));
            }
            QFont f;
            f.setPixelSize(12);
            f.setBold(true);
            p.setFont(f);
            p.setPen(bs->selectedTube() == t ? CYAN : TEXT);
            p.drawText(QRectF(x - 10, base + 6, cw + 20, 16), Qt::AlignCenter, QString("T%1").arg(t + 1));
            f.setBold(false);
            f.setPixelSize(11);
            p.setFont(f);
            p.setPen(s->isFull() ? RED : MUTED);
            p.drawText(QRectF(x - 14, base + 22, cw + 28, 16), Qt::AlignCenter,
                       s->isFull() ? "FULL" : QString("top=%1").arg(s->size() - 1));
            if (!s->isEmpty()) {
                double ty = base - s->size() * ch + ch / 2;
                p.setPen(QPen(YELLOW, 2));
                p.drawLine(QPointF(x + cw + 14, ty), QPointF(x + cw + 3, ty));
                arrowHead(p, QPointF(x + cw + 1, ty), QPointF(x + cw + 14, ty), YELLOW);
            }
        }
        double sy = base + 92;
        title(p, sy - 30, "Linked-list stacks", YELLOW, "push = new node on top, pop = remove the top node");
        verticalStack(p, 30, sy, "Ball Sort UNDO", bs->undoStack()->getTop(), bs->undoStack()->size(), YELLOW, 0);
        verticalStack(p, 210, sy, "Ball Sort REDO", bs->redoStack()->getTop(), bs->redoStack()->size(), CYAN, 0);
        TicTacToePage *ttt = main->ticTacToePage();
        verticalStack(p, 390, sy, "Tic-Tac-Toe undo", ttt->undoStack()->getTop(), ttt->undoStack()->size(), ORANGE, 1);
    }

    // ================= QUEUE (linked) =================
    void drawQueue(QPainter &p) {
        title(p, 28, "Tic-Tac-Toe move queue  (linked list queue)", ORANGE,
              "enqueue at rear after each move, Replay dequeues from front (FIFO)");
        MoveQueue *q = main->ticTacToePage()->moveQueue();
        double y = 100;
        QueueNode *temp = q->getFront();
        if (temp == NULL) {
            tag(p, QPointF(56, y - 14), "front", ORANGE);
            tag(p, QPointF(56, y + 14), "rear", ORANGE, false);
            nullBox(p, QPointF(30, y));
            emptyText(p, y + 70, "front = rear = NULL  (queue is empty - play a Tic-Tac-Toe move)");
            return;
        }
        int k = 0;
        QRectF prev;
        while (temp != NULL) {
            QRectF r = slot(k, 120, 48, 46, 70, y - 24);
            QString text = QString("%1 : cell %2").arg(temp->value / 100 == 1 ? 'X' : 'O').arg(temp->value % 100 + 1);
            if (k > 0) link(p, prev, r, 0, ORANGE);
            node(p, r, { text, "" }, { 3, 0.6 }, ORANGE, k == 0, 1);
            if (k == 0) tag(p, QPointF(r.center().x(), r.top()), "front", ORANGE);
            if (temp->next == NULL) tag(p, QPointF(r.center().x(), r.bottom()), "rear", ORANGE, false);
            prev = r;
            temp = temp->next;
            k++;
        }
        endArrowToNull(p, prev, ORANGE);
    }

    // ================= CIRCULAR QUEUE (array) =================
    void drawCircularQueue(QPainter &p) {
        title(p, 28, "Snake key buffer  (circular queue, array of 4)", CORAL,
              "Enqueue: rear = (rear + 1) % size    Dequeue: front = (front + 1) % size");
        CircularQueue *q = main->snakePage()->keyQueue();
        int size = q->getSize();
        const char *dirs[4] = { "UP", "RIGHT", "DOWN", "LEFT" };
        QPointF c(260, 240);
        double R = 120;
        // which slots are in use (walk front -> rear like the display function)
        bool usedSlot[16] = { false };
        if (!q->IsEmpty()) {
            int k = q->getFront();
            while (true) {
                usedSlot[k] = true;
                if (k == q->getRear()) break;
                k = (k + 1) % size;
            }
        }
        for (int i = 0; i < size; i++) {
            double a0 = -90 + i * 360.0 / size, span = 360.0 / size;
            QPainterPath seg;
            QRectF outer(c.x() - R, c.y() - R, 2 * R, 2 * R), inner(c.x() - R * 0.55, c.y() - R * 0.55, R * 1.1, R * 1.1);
            seg.arcMoveTo(outer, -a0);
            seg.arcTo(outer, -a0, -span + 3);
            seg.arcTo(inner, -a0 - span + 3, span - 3);
            seg.closeSubpath();
            QColor fill = usedSlot[i] ? QColor(255, 130, 90, 120) : QColor(20, 17, 46, 220);
            p.setPen(QPen(usedSlot[i] ? CORAL : QColor(80, 72, 140), 2));
            p.setBrush(fill);
            p.drawPath(seg);
            double mid = (a0 + span / 2) * PI / 180;
            QPointF lc = c + QPointF(qCos(mid) * R * 0.78, qSin(mid) * R * 0.78);
            QFont f;
            f.setPixelSize(13);
            f.setBold(true);
            p.setFont(f);
            p.setPen(usedSlot[i] ? Qt::white : QColor(90, 84, 130));
            p.drawText(QRectF(lc.x() - 40, lc.y() - 18, 80, 18), Qt::AlignCenter, usedSlot[i] ? dirs[q->valueAt(i) % 4] : "empty");
            f.setPixelSize(11);
            f.setBold(false);
            p.setFont(f);
            p.setPen(MUTED);
            p.drawText(QRectF(lc.x() - 40, lc.y(), 80, 16), Qt::AlignCenter, QString("que[%1]").arg(i));
            QPointF oc = c + QPointF(qCos(mid) * (R + 30), qSin(mid) * (R + 30));
            QString mark;
            if (i == q->getFront()) mark = "front";
            if (i == q->getRear()) mark = mark.isEmpty() ? "rear" : "front, rear";
            if (!mark.isEmpty()) {
                f.setBold(true);
                f.setPixelSize(12);
                p.setFont(f);
                p.setPen(CORAL);
                p.drawText(QRectF(oc.x() - 50, oc.y() - 9, 100, 18), Qt::AlignCenter, mark);
            }
        }
        QFont f;
        f.setPixelSize(13);
        p.setFont(f);
        double tx = 470;
        p.setPen(TEXT);
        p.drawText(QPointF(tx, 120), QString("size  = %1").arg(size));
        p.drawText(QPointF(tx, 145), QString("front = %1").arg(q->getFront()));
        p.drawText(QPointF(tx, 170), QString("rear  = %1").arg(q->getRear()));
        p.drawText(QPointF(tx, 195), QString("count = %1").arg(q->count()));
        p.setPen(q->IsEmpty() ? LIME : MUTED);
        p.drawText(QPointF(tx, 235), QString("IsEmpty(): front == -1  ->  %1").arg(q->IsEmpty() ? "true" : "false"));
        p.setPen(q->IsFull() ? RED : MUTED);
        p.drawText(QPointF(tx, 260), QString("IsFull(): (rear+1) %% size == front  ->  %1").arg(q->IsFull() ? "true" : "false").replace("%%", "%"));
        p.setPen(MUTED);
        p.drawText(QPointF(tx, 300), "Start a Neon Snake game and press arrow keys");
        p.drawText(QPointF(tx, 320), "quickly (then pause) to fill the buffer.");
    }

    // ================= DEQUE (doubly linked) =================
    void drawDeque(QPainter &p) {
        title(p, 28, "Snake body  (deque on a doubly linked list)", PINK,
              "insertFront() each step, deleteRear() unless it ate, insertRear() for the golden bonus");
        Deque *d = main->snakePage()->body();
        DequeNode *s = d->getFront();
        if (s == NULL) { emptyText(p, 100, "front = rear = NULL"); return; }
        int i = 0;
        QRectF prev;
        while (s != NULL && i < 30) {
            QRectF r = slot(i, 120, 50, 50, 50, 80);
            if (i > 0) {
                link(p, prev, r, -8, PINK);
                link(p, prev, r, 8, QColor(167, 139, 250), true);
            }
            node(p, r, { "", QString("(%1,%2)").arg(s->row).arg(s->col), "" }, { 0.3, 1.4, 0.3 },
                 i == 0 ? CYAN : PINK, i == 0, 0, 2);
            if (i == 0) tag(p, QPointF(r.center().x(), r.top()), "front (head)", CYAN);
            if (s->next == NULL) tag(p, QPointF(r.center().x(), r.top()), "rear (tail)", PINK);
            prev = r;
            s = s->next;
            i++;
        }
        if (s != NULL) emptyText(p, prev.bottom() + 30, QString("... %1 more nodes up to the rear").arg(d->size() - 30));
    }

};

// =====================================================================
DSViewPage::DSViewPage(MainWindow *m) : Page(m) {
    mode = MODE_SINGLY;
    QVBoxLayout *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 4, 0);
    v->setSpacing(12);
    v->addWidget(makeHeader("DS Inspector",
                            "A live picture of each data structure used in the arcade.",
                            "", "LEARN", LIME));

    QFrame *seg = makeCard(nullptr, "InnerCard");
    QHBoxLayout *sl = new QHBoxLayout(seg);
    sl->setContentsMargins(5, 5, 5, 5);
    sl->setSpacing(4);
    const char *names[DS_MODES] = { "Singly list", "Circular list", "Stacks", "Queue",
                                    "Circular queue", "Deque" };
    for (int i = 0; i < DS_MODES; i++) {
        tabs[i] = makeButton(names[i], "seg");
        tabs[i]->setCheckable(true);
        sl->addWidget(tabs[i]);
        connect(tabs[i], &QPushButton::clicked, this, [this, i]() { setMode(i); });
    }
    v->addWidget(seg);

    info = new QLabel;
    info->setWordWrap(true);
    info->setTextFormat(Qt::RichText);
    info->setStyleSheet("font-size:14px; padding:2px 4px;");
    v->addWidget(info);

    QFrame *card = makeCard();
    QVBoxLayout *cl = new QVBoxLayout(card);
    cl->setContentsMargins(6, 6, 6, 6);
    scroll = new QScrollArea;
    scroll->setWidgetResizable(false);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet("QScrollArea { background: transparent; } QScrollArea > QWidget > QWidget { background: transparent; }");
    canvas = new DSCanvas(m);
    scroll->setWidget(canvas);
    scroll->setMinimumHeight(360);
    cl->addWidget(scroll);
    v->addWidget(card, 1);

    liveTimer = new QTimer(this);
    connect(liveTimer, &QTimer::timeout, this, [this]() {
        canvas->viewWidth = scroll->viewport()->width();
        canvas->rebuild();
    });
    setMode(MODE_SINGLY);
}

void DSViewPage::refresh() {
    canvas->viewWidth = scroll->viewport()->width();
    canvas->rebuild();
    liveTimer->start(400);
}

void DSViewPage::leave() {
    liveTimer->stop();
}

void DSViewPage::setMode(int newMode) {
    mode = newMode;
    for (int i = 0; i < DS_MODES; i++) tabs[i]->setChecked(i == mode);
    canvas->mode = mode;
    canvas->viewWidth = scroll->viewport()->width();
    canvas->rebuild();
    scroll->verticalScrollBar()->setValue(0);

    const char *text[DS_MODES] = {
        "<b style='color:#22e3ff'>Singly linked list</b> - the player records. Each node points to the next one; the last points to NULL.",
        "<b style='color:#9dff4f'>Circular linked list</b> - Tic-Tac-Toe turns and the Home game carousel. The last node points back to the head.",
        "<b style='color:#ffd23f'>Stacks</b> - each Ball Sort tube is an array stack; Undo and Redo are linked-list stacks. Last in, first out.",
        "<b style='color:#ff9f43'>Queue</b> - Tic-Tac-Toe moves are enqueued at the rear; Replay dequeues them from the front. First in, first out.",
        "<b style='color:#ff825a'>Circular queue</b> - the Snake key buffer (array of 4). rear = (rear + 1) % size, so empty slots are reused.",
        "<b style='color:#ff6ec7'>Deque (doubly linked list)</b> - the Snake body. insertFront adds the new head, deleteRear removes the tail."
    };
    info->setText(text[mode]);
}
