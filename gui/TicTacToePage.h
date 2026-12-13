#ifndef TICTACTOEPAGE_H
#define TICTACTOEPAGE_H

#include "Page.h"
#include "TurnList.h"
#include "MoveStack.h"
#include "MoveQueue.h"
#include <QComboBox>
#include <QTimer>

class TttBoard;
class TurnRing;

// Tic-Tac-Toe
//   Turns  = TurnList  (CIRCULAR linked list: X -> O -> back to X)
//   Undo   = MoveStack (STACK: last move is taken back first)
//   Replay = MoveQueue (QUEUE: moves are shown again in play order)
class TicTacToePage : public Page {
public:
    explicit TicTacToePage(MainWindow *m);
    void refresh() override;
    void leave() override;

    void cellClicked(int cell);

    // read-only access for the board, the ring and the DS Inspector
    char cell(int i) { return board[i]; }
    bool isStarted() { return started; }
    bool isOver() { return gameOver; }
    bool isReplaying() { return replaying; }
    int winCell(int k) { return winLine[k]; }
    TurnList* turnList() { return &turns; }
    MoveStack* undoStack() { return &undo; }
    MoveQueue* moveQueue() { return &moveLog; }
    void setDifficulty(int d);       // 0 easy, 1 medium, 2 impossible

private:
    void startMatch();
    void makeMove(int cell);
    void undoOne();
    void doUndo();
    void doReplay();
    void computerMove();
    int  bestMove(char me);
    int  minimax(char me, char turn, int depth);
    char findWinner();
    char winnerOf(const char b[]);
    void finishGame(char winner);
    void updatePanel();
    bool isComputerTurn();

    char board[9];
    TurnList turns;
    MoveStack undo;
    MoveQueue moveLog;
    bool started;
    bool gameOver;
    bool replaying;
    bool oStarts;
    int difficulty;
    int winLine[3];
    int sessionX, sessionO, sessionDraws;
    int aiToken;
    int replayStep, replayTotal;
    QTimer *replayTimer;

    TttBoard *boardView;
    TurnRing *ring;
    QComboBox *opponentBox;
    QPushButton *diffBtn[3];
    QLabel *xLabel;
    QLabel *starterLabel;
    QLabel *status;
    QLabel *scoreX, *scoreO, *scoreD;
    QPushButton *undoBtn;
    QPushButton *replayBtn;
};

#endif
