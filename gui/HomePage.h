#ifndef HOMEPAGE_H
#define HOMEPAGE_H

#include "Page.h"
#include <QTimer>

class HeroBanner;
class CarouselArt;

// Home screen: player banner + featured game carousel
//   carousel -> CIRCULAR linked list (GameCarousel)
class HomePage : public Page {
public:
    explicit HomePage(MainWindow *m);
    void refresh() override;
    void leave() override;

private:
    void showCard();
    void rotateCarousel(bool forward, bool manual);

    HeroBanner *hero;
    CarouselArt *art;
    QLabel *cardPos;
    QLabel *cardTitle;
    QLabel *cardTag;
    QLabel *cardDs;
    QLabel *dots;
    QPushButton *playBtn;
    QTimer *animTimer;
    QTimer *autoTimer;
    double phase;
};

#endif
