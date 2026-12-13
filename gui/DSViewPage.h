#ifndef DSVIEWPAGE_H
#define DSVIEWPAGE_H

#include "Page.h"
#include <QScrollArea>
#include <QTimer>

class DSCanvas;

const int DS_MODES = 6;

// tab numbers (used by the "View in DS Inspector" buttons in the games)
enum DSTab { DS_SINGLY = 0, DS_CIRCULAR, DS_STACKS, DS_QUEUE, DS_CQUEUE, DS_DEQUE };

// DS Inspector: live pictures of every structure in memory.
// It only READS the structures (walks the pointers / arrays) and draws them.
class DSViewPage : public Page {
public:
    explicit DSViewPage(MainWindow *m);
    void refresh() override;
    void leave() override;
    void setMode(int mode);

private:
    DSCanvas *canvas;
    QScrollArea *scroll;
    QPushButton *tabs[DS_MODES];
    QLabel *info;
    QTimer *liveTimer;
    int mode;
};

#endif
