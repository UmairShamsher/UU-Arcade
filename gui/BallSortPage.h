#ifndef BALLSORTPAGE_H
#define BALLSORTPAGE_H

#include "Page.h"
#include "TubeStack.h"
#include "MoveStack.h"
#include <QTimer>
#include <QElapsedTimer>

class BallSortBoard;

const int MAX_TUBES = 9;
const int TUBE_CAPACITY = 4;

// Ball Sort Puzzle
//   every tube  = TubeStack  (stack using an array: push / pop / peek / isFull)
//   Undo / Redo = two MoveStacks (linked-list stacks), like a browser's
//                 back and forward buttons:
//                   new move -> push on undo, clear redo
//                   Undo     -> pop undo, push on redo
//                   Redo     -> pop redo, push on undo
class BallSortPage : public Page {
public:
    explicit BallSortPage(MainWindow *m);
    ~BallSortPage();
    void refresh() override;
    void leave() override;

    // called by the board
    void tubeClicked(int index);
    void keyPressed(int key);

    // read-only access for the board and the DS Inspector
    int tubeCount() { return tubes; }
    TubeStack* tube(int i) { return tube_[i]; }
    MoveStack* undoStack() { return &undo; }
    MoveStack* redoStack() { return &redo; }
    int selectedTube() { return selected; }
    bool isSolved() { return solved; }
    int lastScore() { return score; }
    void setLevel(int level);       // 0 easy, 1 medium, 2 hard

private:
    void newPuzzle();
    void restart();
    void doUndo();
    void doRedo();
    bool tryMove(int from, int to);
    void moveBall(int from, int to);
    void checkWin();
    void updatePanel();
    void setStatus(const QString &text, QColor color);

    TubeStack *tube_[MAX_TUBES];
    int tubes;
    int colours;
    int level;
    int start[MAX_TUBES][TUBE_CAPACITY];   // starting layout (for Restart)
    int startCount[MAX_TUBES];
    MoveStack undo;
    MoveStack redo;
    int selected;
    int moves;
    int undos;
    bool solved;
    int score;
    bool started;
    QElapsedTimer clock;
    int finalSeconds;

    BallSortBoard *board;
    QPushButton *levelBtn[3];
    QLabel *movesLabel;
    QLabel *timeLabel;
    QLabel *solvedLabel;
    QLabel *scoreLabel;
    QLabel *bestLabel;
    QLabel *status;
    QPushButton *undoBtn;
    QPushButton *redoBtn;
    QTimer *secondTimer;
};

#endif
