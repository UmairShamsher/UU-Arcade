#ifndef SNAKEPAGE_H
#define SNAKEPAGE_H

#include "Page.h"
#include "Deque.h"
#include "CircularQueue.h"
#include <QTimer>

class SnakeBoard;

const int SNAKE_COLS = 26;
const int SNAKE_ROWS = 18;
const int KEY_BUFFER = 4;

// Direction codes stored in the key queue
enum Direction { DIR_UP = 0, DIR_RIGHT, DIR_DOWN, DIR_LEFT };

// Neon Snake
//   Body = Deque         (DOUBLY linked list: insertFront + deleteRear every step)
//   Keys = CircularQueue (ARRAY circular queue of size 4: Enqueue on key press,
//                         Dequeue one direction per step)
class SnakePage : public Page {
public:
    explicit SnakePage(MainWindow *m);
    void refresh() override;
    void leave() override;

    void keyInput(int key);        // called by the board

    // read-only access for the board and the DS Inspector
    Deque* body() { return &snake; }
    CircularQueue* keyQueue() { return &keys; }
    int foodRow() { return foodR; }
    int foodCol() { return foodC; }
    bool hasBonus() { return bonusLeft > 0; }
    int bonusRow() { return bonusR; }
    int bonusCol() { return bonusC; }
    double bonusFraction() { return bonusLeft / 60.0; }
    int state() { return gameState; }     // 0 ready, 1 running, 2 paused, 3 over
    int currentScore() { return score; }
    bool portalMode() { return wrapMode; }

private:
    void startGame();
    void togglePause();
    void step();
    void placeFood();
    void placeBonus();
    void gameOver(const QString &reason);
    void updatePanel();
    void setMode(bool wrap);

    Deque snake;
    CircularQueue keys;
    int direction;
    int foodR, foodC;
    int bonusR, bonusC, bonusLeft;    // bonusLeft = steps until the bonus disappears
    int score;
    int eaten;
    int gameState;
    bool wrapMode;
    QTimer *timer;

    SnakeBoard *board;
    QLabel *scoreLabel;
    QLabel *lengthLabel;
    QLabel *bestLabel;
    QLabel *speedLabel;
    QPushButton *startBtn;
    QPushButton *pauseBtn;
    QPushButton *modeBtn[2];
};

#endif
