# U&U Arcade - Qt project file (works with Qt 5.12+ and Qt 6)
QT += core gui widgets sql
CONFIG += c++17
TARGET = UU_Arcade
TEMPLATE = app

INCLUDEPATH += datastructures database gui

HEADERS += \
    datastructures/PlayerList.h \
    datastructures/TurnList.h \
    datastructures/GameCarousel.h \
    datastructures/TubeStack.h \
    datastructures/MoveStack.h \
    datastructures/MoveQueue.h \
    datastructures/Deque.h \
    datastructures/CircularQueue.h \
    database/Database.h \
    gui/Theme.h \
    gui/Effects.h \
    gui/GameArt.h \
    gui/Achievements.h \
    gui/SplashScreen.h \
    gui/Validation.h \
    gui/Page.h \
    gui/MainWindow.h \
    gui/LoginPage.h \
    gui/HomePage.h \
    gui/PlayersPage.h \
    gui/BallSortPage.h \
    gui/TicTacToePage.h \
    gui/SnakePage.h \
    gui/DSViewPage.h

SOURCES += \
    main.cpp \
    database/Database.cpp \
    gui/MainWindow.cpp \
    gui/LoginPage.cpp \
    gui/HomePage.cpp \
    gui/PlayersPage.cpp \
    gui/BallSortPage.cpp \
    gui/TicTacToePage.cpp \
    gui/SnakePage.cpp \
    gui/DSViewPage.cpp
