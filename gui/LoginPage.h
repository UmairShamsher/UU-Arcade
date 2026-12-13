#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include "Page.h"
#include <QLineEdit>
#include <QStackedWidget>
#include <QTimer>

// Login / Register screen.
// Register -> PlayerList::insertAtEnd()   (duplicate IDs are rejected)
// Login    -> PlayerList::login()  (searchById + password check)
class ArtStrip;

class LoginPage : public Page {
public:
    explicit LoginPage(MainWindow *m);
    void refresh() override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void showTab(int tab);
    void doLogin();
    void doRegister();
    void setMessage(const QString &text, bool error);

    QPushButton *tabLogin;
    QPushButton *tabRegister;
    QStackedWidget *forms;
    QLineEdit *loginId;
    QLineEdit *loginPw;
    QLineEdit *regId;
    QLineEdit *regName;
    QLineEdit *regPw;
    QLineEdit *regPw2;
    QLabel *message;
    QTimer *animTimer;
    ArtStrip *artStrip;
    double phase;
};

#endif
