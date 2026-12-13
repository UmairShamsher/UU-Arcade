// =====================================================================
//  U&U Arcade  -  Data Structures Assignment 2
//  Muhammad Ubaid Ullah (251201008)  -  Umair Shamsher (251201041)
//
//  datastructures/  : linked lists, stacks, queues and a deque (plain C++, no Qt)
//  gui/             : Qt screens that call those data structure functions
//  database/        : optional SQLite save / load of the linked lists
// =====================================================================

#include <QApplication>
#include <QStyleFactory>
#include <QPalette>
#include <QScreen>
#include "MainWindow.h"
#include "Theme.h"
#include "SplashScreen.h"

int main(int argc, char *argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    QApplication app(argc, argv);
    app.setApplicationName("U&U Arcade");
    app.setStyle(QStyleFactory::create("Fusion"));

    QFont font("Segoe UI");
    font.setPixelSize(13);
    app.setFont(font);

    // dark palette (dialogs and pop-ups use it)
    QPalette pal;
    pal.setColor(QPalette::Window, Theme::PANEL);
    pal.setColor(QPalette::WindowText, Theme::TEXT);
    pal.setColor(QPalette::Base, QColor(15, 13, 34));
    pal.setColor(QPalette::AlternateBase, QColor(19, 17, 48));
    pal.setColor(QPalette::Text, Theme::TEXT);
    pal.setColor(QPalette::Button, Theme::PANEL2);
    pal.setColor(QPalette::ButtonText, Theme::TEXT);
    pal.setColor(QPalette::Highlight, Theme::PURPLE);
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::ToolTipBase, Theme::PANEL);
    pal.setColor(QPalette::ToolTipText, Theme::TEXT);
    pal.setColor(QPalette::PlaceholderText, Theme::MUTED);
    app.setPalette(pal);
    app.setStyleSheet(Theme::styleSheet());

    MainWindow window;
    SplashScreen splash;
    QScreen *screen = app.primaryScreen();
    if (screen != nullptr)
        splash.move(screen->availableGeometry().center() - QPoint(splash.width() / 2, splash.height() / 2));
    splash.onFinished = [&]() {
        if (screen != nullptr && screen->availableGeometry().height() < 900)
            window.showMaximized();        // small laptop screen: use all of it
        else
            window.show();
        splash.close();
    };
    splash.show();
    splash.start();
    return app.exec();
}
