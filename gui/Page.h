#ifndef PAGE_H
#define PAGE_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "Theme.h"

class MainWindow;

// Base class for every screen. refresh() redraws it from the data
// structures; leave() runs when the user switches to another screen.
class Page : public QWidget {
public:
    explicit Page(MainWindow *m) : QWidget(nullptr), main(m) {}
    virtual void refresh() {}
    virtual void leave() {}

protected:
    MainWindow *main;

    // Eyebrow + title + subtitle + a chip naming the data structures used here
    QWidget* makeHeader(const QString &title, const QString &subtitle, const QString &dsChip,
                        const QString &eyebrow = "", QColor accent = Theme::CYAN) {
        QWidget *w = new QWidget;
        QHBoxLayout *row = new QHBoxLayout(w);
        row->setContentsMargins(0, 0, 0, 0);
        QVBoxLayout *col = new QVBoxLayout;
        col->setSpacing(1);
        if (!eyebrow.isEmpty()) {
            QLabel *e = Theme::makeLabel(eyebrow, "Eyebrow");
            e->setStyleSheet(QString("color:%1;").arg(accent.name()));
            QFont f = e->font();
            f.setLetterSpacing(QFont::AbsoluteSpacing, 2);
            e->setFont(f);
            col->addWidget(e);
        }
        col->addWidget(Theme::makeLabel(title, "H1"));
        col->addWidget(Theme::makeLabel(subtitle, "Muted"));
        row->addLayout(col);
        row->addStretch();
        if (!dsChip.isEmpty()) {
            QLabel *chip = Theme::makeLabel(dsChip, "Chip");
            chip->setTextFormat(Qt::RichText);
            row->addWidget(chip, 0, Qt::AlignTop);
        }
        return w;
    }
};

#endif
