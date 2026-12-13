#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QStackedLayout>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QLabel>
#include <QPushButton>
#include <QButtonGroup>

#include "PlayerList.h"
#include "GameCarousel.h"
#include "Database.h"

class Page;
class LoginPage;
class BallSortPage;
class TicTacToePage;
class SnakePage;
class NavButton;

// Screen numbers inside the content area
enum PageIndex {
    PAGE_HOME = 0,
    PAGE_BALLSORT,
    PAGE_TTT,
    PAGE_SNAKE,
    PAGE_PLAYERS,
    PAGE_DSVIEW,
    PAGE_COUNT
};

// Message kinds for the pop-up toast
enum ToastKind { TOAST_INFO = 0, TOAST_SUCCESS, TOAST_ERROR };

// ---------------------------------------------------------------------
//  MainWindow owns the shared data structures. Every screen gets a
//  pointer to it, calls the list operations, then refreshes itself.
// ---------------------------------------------------------------------
class MainWindow : public QWidget {
public:
    MainWindow();

    // ---- shared data structures ----
    PlayerList   players;      // SINGLY linked list
    GameCarousel carousel;     // CIRCULAR linked list (home screen)
    PlayerNode  *currentUser;  // logged-in player (a node inside "players")
    Database     db;

    // ---- services used by the screens ----
    void logOp(const QString &structure, const QString &operation, bool ok = true);
    void toast(const QString &message, int kind = TOAST_INFO);
    void saveData();
    void goToPage(int index);
    void loginAs(PlayerNode *player);
    void logout();
    void gameFinished(const QString &game);   // refresh the player card and save
    void refreshUserChip();
    void openInspector(int mode);      // jump to one DS Inspector tab

    // the DS Inspector reads the game structures through these
    BallSortPage*  ballSortPage()  { return ballSort; }
    TicTacToePage* ticTacToePage() { return ticTacToe; }
    SnakePage*     snakePage()     { return snake; }
    Page*          page(int index) { return pages[index]; }

protected:
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void buildShell();
    void openDatabase();
    void seedSampleData();
    void placeToast();

    QStackedLayout *rootStack;     // 0 = login screen, 1 = app
    LoginPage *loginPage;
    QWidget *shell;
    QStackedWidget *content;
    Page *pages[PAGE_COUNT];
    NavButton *navButtons[PAGE_COUNT];
    BallSortPage *ballSort;
    TicTacToePage *ticTacToe;
    SnakePage *snake;
    int currentPage;

    QWidget *userCard;

    QTextBrowser *opLog;
    QLabel *opCountLabel;
    int opCount;

    QLabel *toastLabel;
    int toastId;
};

#endif
