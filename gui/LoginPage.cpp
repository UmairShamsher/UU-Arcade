#include "LoginPage.h"
#include "MainWindow.h"
#include "Validation.h"

#include <QGraphicsDropShadowEffect>
#include "GameArt.h"
#include <QtMath>

using namespace Theme;

// Four animated game previews under the title
class ArtStrip : public QWidget {
public:
    explicit ArtStrip(double *ph) : phase(ph) { setFixedHeight(150); setMinimumWidth(480); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const char *names[3] = { "BALL SORT", "TIC-TAC-TOE", "NEON SNAKE" };
        const char *ds[3] = { "stacks", "circular list + queue", "deque + circular queue" };
        double gap = 14, w = (width() - 2 * gap) / 3.0;
        if (w > 210) w = 210;
        for (int i = 0; i < 3; i++) {
            QRectF r(i * (w + gap), 0, w, 104);
            GameArt::draw(p, r, i + 1, *phase * 25 + i, 14);
            QFont f;
            f.setPixelSize(11);
            f.setBold(true);
            p.setFont(f);
            p.setPen(gameColor(i + 1));
            p.drawText(QRectF(r.left(), r.bottom() + 6, w, 16), Qt::AlignLeft, names[i]);
            f.setBold(false);
            p.setFont(f);
            p.setPen(MUTED);
            p.drawText(QRectF(r.left(), r.bottom() + 22, w, 16), Qt::AlignLeft, ds[i]);
        }
    }
private:
    double *phase;
};

static QLineEdit* field(const QString &placeholder, bool password = false) {
    QLineEdit *e = new QLineEdit;
    e->setPlaceholderText(placeholder);
    e->setMinimumHeight(42);
    if (password) e->setEchoMode(QLineEdit::Password);
    return e;
}

LoginPage::LoginPage(MainWindow *m) : Page(m) {
    phase = 0;
    QHBoxLayout *outer = new QHBoxLayout(this);
    outer->setContentsMargins(80, 60, 80, 60);
    outer->setSpacing(40);

    // ---------------- left: big neon title ----------------
    QVBoxLayout *left = new QVBoxLayout;
    left->addStretch();
    QLabel *big = new QLabel("U&U");
    big->setTextFormat(Qt::PlainText);
    QFont bf;
    bf.setPixelSize(110);
    bf.setBold(true);
    big->setFont(bf);
    big->setStyleSheet("color:#22e3ff;");
    QGraphicsDropShadowEffect *glow = new QGraphicsDropShadowEffect;
    glow->setColor(CYAN);
    glow->setBlurRadius(50);
    glow->setOffset(0, 0);
    big->setGraphicsEffect(glow);
    left->addWidget(big);

    QLabel *arcade = new QLabel("ARCADE");
    QFont af;
    af.setPixelSize(64);
    af.setBold(true);
    af.setLetterSpacing(QFont::AbsoluteSpacing, 14);
    arcade->setFont(af);
    arcade->setStyleSheet("color:#ffffff;");
    QGraphicsDropShadowEffect *glow2 = new QGraphicsDropShadowEffect;
    glow2->setColor(MAGENTA);
    glow2->setBlurRadius(40);
    glow2->setOffset(0, 0);
    arcade->setGraphicsEffect(glow2);
    left->addWidget(arcade);
    left->addSpacing(14);

    QLabel *tag = makeLabel("Three games. Seven kinds of data structure. One arcade.\n"
                            "Every move you make runs a linked list, stack or queue operation.", "Muted");
    tag->setStyleSheet("font-size:16px;");
    left->addWidget(tag);
    left->addSpacing(22);

    artStrip = new ArtStrip(&phase);
    left->addWidget(artStrip);
    left->addStretch();
    outer->addLayout(left, 1);

    // ---------------- right: login / register card ----------------
    QFrame *card = makeCard();
    card->setFixedWidth(420);
    card->setStyleSheet("QFrame#Card { background: rgba(21,19,43,235); border:1px solid #3a3470; border-radius:22px; }");
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect;
    shadow->setColor(QColor(139, 92, 246, 120));
    shadow->setBlurRadius(60);
    shadow->setOffset(0, 10);
    card->setGraphicsEffect(shadow);

    QVBoxLayout *c = new QVBoxLayout(card);
    c->setContentsMargins(32, 30, 32, 28);
    c->setSpacing(12);
    c->addWidget(makeLabel("Player Portal", "H2"));
    c->addWidget(makeLabel("Log in or create a new player record.", "Muted"));
    c->addSpacing(6);

    QFrame *seg = makeCard(nullptr, "InnerCard");
    QHBoxLayout *sl = new QHBoxLayout(seg);
    sl->setContentsMargins(4, 4, 4, 4);
    tabLogin = makeButton("LOG IN", "seg");
    tabRegister = makeButton("REGISTER", "seg");
    tabLogin->setCheckable(true);
    tabRegister->setCheckable(true);
    sl->addWidget(tabLogin);
    sl->addWidget(tabRegister);
    c->addWidget(seg);

    forms = new QStackedWidget;

    // login form
    QWidget *lf = new QWidget;
    QVBoxLayout *l = new QVBoxLayout(lf);
    l->setContentsMargins(0, 8, 0, 0);
    l->setSpacing(8);
    l->addWidget(makeLabel("PLAYER ID", "Section"));
    loginId = field("e.g. 251201000");
    l->addWidget(loginId);
    l->addWidget(makeLabel("PASSWORD", "Section"));
    loginPw = field("Your password", true);
    l->addWidget(loginPw);
    l->addSpacing(8);
    QPushButton *loginBtn = makeButton("ENTER ARCADE", "primary");
    loginBtn->setMinimumHeight(46);
    l->addWidget(loginBtn);
    QLabel *hint = makeLabel("Sample player:  ID 251201000  -  password 1234", "Muted");
    hint->setStyleSheet("font-size:12px;");
    hint->setAlignment(Qt::AlignCenter);
    l->addWidget(hint);
    l->addStretch();
    forms->addWidget(lf);

    // register form
    QWidget *rf = new QWidget;
    QVBoxLayout *rl = new QVBoxLayout(rf);
    rl->setContentsMargins(0, 8, 0, 0);
    rl->setSpacing(8);
    rl->addWidget(makeLabel("PLAYER ID (UNIQUE)", "Section"));
    regId = field("Digits only, e.g. 1004");
    rl->addWidget(regId);
    rl->addWidget(makeLabel("FULL NAME", "Section"));
    regName = field("e.g. Hassan Tariq");
    rl->addWidget(regName);
    rl->addWidget(makeLabel("PASSWORD", "Section"));
    regPw = field("At least 4 characters", true);
    rl->addWidget(regPw);
    regPw2 = field("Confirm password", true);
    rl->addWidget(regPw2);
    rl->addSpacing(6);
    QPushButton *regBtn = makeButton("CREATE PLAYER", "primary");
    regBtn->setMinimumHeight(46);
    rl->addWidget(regBtn);
    forms->addWidget(rf);

    c->addWidget(forms);
    message = new QLabel;
    message->setWordWrap(true);
    message->setMinimumHeight(40);
    c->addWidget(message);

    outer->addWidget(card, 0, Qt::AlignVCenter);

    connect(tabLogin, &QPushButton::clicked, this, [this]() { showTab(0); });
    connect(tabRegister, &QPushButton::clicked, this, [this]() { showTab(1); });
    connect(loginBtn, &QPushButton::clicked, this, [this]() { doLogin(); });
    connect(loginPw, &QLineEdit::returnPressed, this, [this]() { doLogin(); });
    connect(loginId, &QLineEdit::returnPressed, this, [this]() { loginPw->setFocus(); });
    connect(regBtn, &QPushButton::clicked, this, [this]() { doRegister(); });
    connect(regPw2, &QLineEdit::returnPressed, this, [this]() { doRegister(); });

    animTimer = new QTimer(this);
    connect(animTimer, &QTimer::timeout, this, [this]() {
        if (!isVisible()) return;      // no animation while hidden
        phase += 0.012;
        update();
        artStrip->update();
    });
    animTimer->start(40);
    showTab(0);
}

void LoginPage::refresh() {
    loginPw->clear();
    regId->clear();
    regName->clear();
    regPw->clear();
    regPw2->clear();
    setMessage("", false);
    showTab(0);
}

void LoginPage::showTab(int tab) {
    forms->setCurrentIndex(tab);
    // only the visible form decides the card height
    for (int i = 0; i < forms->count(); i++)
        forms->widget(i)->setSizePolicy(QSizePolicy::Preferred, i == tab ? QSizePolicy::Preferred : QSizePolicy::Ignored);
    forms->adjustSize();
    tabLogin->setChecked(tab == 0);
    tabRegister->setChecked(tab == 1);
    setMessage("", false);
    if (tab == 0) loginId->setFocus();
    else regId->setFocus();
}

void LoginPage::setMessage(const QString &text, bool error) {
    message->setText(text);
    message->setStyleSheet(error ? "color:#ff8fa3; font-weight:600;" : "color:#9dff4f; font-weight:600;");
}

// LOGIN -> PlayerList::login(id, hash)  (inside: searchById, then compare password)
void LoginPage::doLogin() {
    int id = 0;
    QString err = Validation::checkId(loginId->text(), id);
    if (err.isEmpty() && loginPw->text().isEmpty()) err = "Password is required.";
    if (!err.isEmpty()) {
        setMessage(err, true);
        return;
    }
    if (main->players.isEmpty()) {
        setMessage("No players registered yet. Create one in the Register tab.", true);
        return;
    }
    PlayerNode *p = main->players.login(id, hashPassword(loginPw->text()).toStdString());
    main->logOp("SINGLY", QString("PlayerList::login(%1) -> searchById() traverses head -> NULL").arg(id), p != NULL);
    if (p == NULL) {
        if (main->players.searchById(id) == NULL)
            setMessage(QString("No player with ID %1. Register first.").arg(id), true);
        else
            setMessage("Wrong password. Try again.", true);
        loginPw->clear();
        return;
    }
    loginPw->clear();
    main->loginAs(p);
}

// REGISTER -> PlayerList::insertAtEnd(id, name, hash)
void LoginPage::doRegister() {
    int id = 0;
    QString err = Validation::checkId(regId->text(), id);
    if (err.isEmpty()) err = Validation::checkName(regName->text());
    if (err.isEmpty()) err = Validation::checkPassword(regPw->text());
    if (err.isEmpty() && regPw->text() != regPw2->text()) err = "Passwords do not match.";
    if (!err.isEmpty()) {
        setMessage(err, true);
        return;
    }
    QString name = regName->text().simplified();
    bool ok = main->players.insertAtEnd(id, name.toStdString(), hashPassword(regPw->text()).toStdString());
    main->logOp("SINGLY", QString("PlayerList::insertAtEnd(%1, \"%2\")").arg(id).arg(name), ok);
    if (!ok) {
        setMessage(QString("Duplicate entry: player ID %1 already exists.").arg(id), true);
        return;
    }
    main->saveData();
    loginId->setText(QString::number(id));
    showTab(0);
    setMessage("Player created! Log in with your new ID.", false);
    loginPw->setFocus();
}

// Animated neon background: glowing orbs + a perspective grid
void LoginPage::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    int w = width(), h = height();

    QLinearGradient bg(0, 0, 0, h);
    bg.setColorAt(0, QColor(13, 10, 34));
    bg.setColorAt(1, QColor(8, 7, 20));
    p.fillRect(rect(), bg);

    // floating orbs
    QColor orbColors[5] = { CYAN, MAGENTA, PURPLE, LIME, YELLOW };
    for (int i = 0; i < 5; i++) {
        double x = w * (0.15 + 0.18 * i) + qSin(phase * (0.6 + i * 0.13) + i) * 60;
        double y = h * (0.25 + 0.12 * (i % 3)) + qCos(phase * (0.5 + i * 0.1) + i * 2) * 50;
        double r = 160 + 40 * (i % 2);
        QRadialGradient g(QPointF(x, y), r);
        QColor c = orbColors[i];
        c.setAlpha(42);
        g.setColorAt(0, c);
        c.setAlpha(0);
        g.setColorAt(1, c);
        p.setBrush(g);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(x, y), r, r);
    }

    // synthwave grid in the bottom third
    double horizon = h * 0.68;
    QPen gridPen(QColor(139, 92, 246, 60), 1);
    p.setPen(gridPen);
    for (int i = -20; i <= 20; i++) {
        double xb = w / 2.0 + i * (w / 12.0);
        p.drawLine(QPointF(w / 2.0 + i * 18, horizon), QPointF(xb, h));
    }
    double offset = fmod(phase * 60, 40);
    for (int k = 0; k < 14; k++) {
        double t = (k * 40 + offset) / 560.0;
        double y = horizon + (h - horizon) * t * t;
        QColor lc(34, 227, 255, (int)(20 + 60 * t));
        p.setPen(QPen(lc, 1));
        p.drawLine(QPointF(0, y), QPointF(w, y));
    }
    QLinearGradient fade(0, horizon - 40, 0, horizon + 30);
    fade.setColorAt(0, QColor(13, 10, 34, 255));
    fade.setColorAt(1, QColor(13, 10, 34, 0));
    p.fillRect(QRectF(0, horizon - 40, w, 70), fade);
}
