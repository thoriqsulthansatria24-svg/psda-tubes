#include "mainwindow.h"
#include "inventariswindow.h"
#include <QMessageBox>
#include <QMap>
#include <QPainter>
#include <QGraphicsDropShadowEffect>

struct AkunData { QString password; QString role; };
static const QMap<QString,AkunData> daftarAkun = {
    {"admin@gmail.com", {"admin123", "admin"}},
    {"user@gmail.com",  {"user123",  "user" }}
};

static const QString QSS_LOGIN = R"(
QMainWindow { background: #0B0D1A; }
QWidget#central { background: transparent; }
QFrame#card {
    background-color: #12152A;
    border: 1px solid #1E2245;
    border-radius: 24px;
}
QLabel#lbJudul {
    font-size: 22px;
    font-weight: 800;
    color: #EAEEFF;
    background: transparent;
}
QLabel#lbSub {
    font-size: 13px;
    color: #444D70;
    background: transparent;
}
QLabel#lbLogo {
    font-size: 26px;
    background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #6C63FF,stop:1 #3ECFCF);
    border-radius: 14px;
}
QLineEdit {
    background: #0B0D1A;
    border: 1px solid #1E2245;
    border-radius: 10px;
    padding: 11px 14px;
    font-size: 14px;
    color: #C0C8E8;
    selection-background-color: #6C63FF;
}
QLineEdit:focus {
    border: 1.5px solid #6C63FF;
    background: #0E1020;
}
QLineEdit:hover { border-color: #2A3060; }
QFrame#passFrame {
    background: #0B0D1A;
    border: 1px solid #1E2245;
    border-radius: 10px;
}
QLineEdit#inputPass {
    background: transparent;
    border: none;
    border-radius: 0;
    padding: 11px 14px;
    font-size: 14px;
    color: #C0C8E8;
}
QLineEdit#inputPass:focus { border: none; background: transparent; }
QPushButton#btnEye {
    background: transparent;
    border: none;
    color: #444D70;
    font-size: 16px;
    padding: 0 6px;
}
QPushButton#btnEye:hover { color: #9CA3AF; }
QPushButton#btnLogin {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #6C63FF,stop:1 #3ECFCF);
    color: #fff;
    font-size: 14px;
    font-weight: 700;
    border: none;
    border-radius: 11px;
    padding: 13px;
}
QPushButton#btnLogin:hover {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #7D75FF,stop:1 #50E0E0);
}
QPushButton#btnLogin:pressed {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #5A52EE,stop:1 #2EC0C0);
}
)";

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Sistem Inventaris — Login");
    setFixedSize(440, 580);
    setStyleSheet(QSS_LOGIN);
    setupUI();
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    QMainWindow::paintEvent(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    auto drawRing = [&](qreal cx, qreal cy, qreal r, QColor c, qreal alpha) {
        c.setAlphaF(alpha);
        p.setPen(QPen(c, 1));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(cx, cy), r, r);
    };
    drawRing(-30,  -30, 180, QColor(108, 99,255), 0.12);
    drawRing(-30,  -30, 120, QColor(108, 99,255), 0.08);
    drawRing(460, 610,  200, QColor( 62,207,207), 0.10);
    drawRing(460, 610,  130, QColor( 62,207,207), 0.07);
}

void MainWindow::setupUI()
{
    central = new QWidget(this);
    central->setObjectName("central");
    setCentralWidget(central);

    QVBoxLayout *outer = new QVBoxLayout(central);
    outer->setAlignment(Qt::AlignCenter);
    outer->setContentsMargins(40, 40, 40, 40);

    QFrame *card = new QFrame();
    card->setObjectName("card");
    card->setFixedWidth(360);

    QGraphicsDropShadowEffect *sh = new QGraphicsDropShadowEffect(card);
    sh->setBlurRadius(60);
    sh->setColor(QColor(108, 99, 255, 60));
    sh->setOffset(0, 12);
    card->setGraphicsEffect(sh);

    QVBoxLayout *cl = new QVBoxLayout(card);
    cl->setContentsMargins(36, 38, 36, 38);
    cl->setSpacing(0);

    // Logo
    QLabel *logo = new QLabel(" ");
    logo->setObjectName("lbLogo");
    logo->setFixedSize(56, 56);
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet(
        "background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #6C63FF,stop:1 #3ECFCF);"
        "border-radius:14px; font-size:26px;"
        );

    QHBoxLayout *logoRow = new QHBoxLayout();
    logoRow->addStretch();
    logoRow->addWidget(logo);
    logoRow->addStretch();
    cl->addLayout(logoRow);
    cl->addSpacing(20);

    // Judul
    labelJudul = new QLabel("Selamat Datang");
    labelJudul->setObjectName("lbJudul");
    labelJudul->setAlignment(Qt::AlignCenter);
    cl->addWidget(labelJudul);

    QLabel *sub = new QLabel("Masuk ke Sistem Inventaris Anda");
    sub->setObjectName("lbSub");
    sub->setAlignment(Qt::AlignCenter);
    cl->addWidget(sub);
    cl->addSpacing(30);

    auto makeFieldLabel = [](const QString &txt) -> QLabel* {
        QLabel *l = new QLabel(txt);
        l->setStyleSheet("font-size:10px;font-weight:700;color:#444D70;letter-spacing:1.2px;background:transparent;");
        return l;
    };

    // Email
    cl->addWidget(makeFieldLabel("EMAIL"));
    cl->addSpacing(6);
    inputEmail = new QLineEdit();
    inputEmail->setPlaceholderText("contoh@email.com");
    inputEmail->setFixedHeight(46);
    cl->addWidget(inputEmail);
    cl->addSpacing(18);

    // Password
    cl->addWidget(makeFieldLabel("PASSWORD"));
    cl->addSpacing(6);

    QFrame *passFrame = new QFrame();
    passFrame->setObjectName("passFrame");
    passFrame->setFixedHeight(46);

    QHBoxLayout *passRow = new QHBoxLayout(passFrame);
    passRow->setContentsMargins(0, 0, 8, 0);
    passRow->setSpacing(0);

    inputPassword = new QLineEdit();
    inputPassword->setObjectName("inputPass");
    inputPassword->setPlaceholderText("Kata sandi");
    inputPassword->setEchoMode(QLineEdit::Password);

    btnShowPass = new QPushButton("O");
    btnShowPass->setObjectName("btnEye");
    btnShowPass->setFixedSize(32, 32);
    btnShowPass->setCursor(Qt::PointingHandCursor);
    btnShowPass->setCheckable(true);

    passRow->addWidget(inputPassword);
    passRow->addWidget(btnShowPass);
    cl->addWidget(passFrame);
    cl->addSpacing(28);

    // Tombol login
    btnLogin = new QPushButton("Masuk ke Sistem");
    btnLogin->setObjectName("btnLogin");
    btnLogin->setFixedHeight(48);
    btnLogin->setCursor(Qt::PointingHandCursor);
    cl->addWidget(btnLogin);

    outer->addWidget(card);

    connect(btnLogin,     &QPushButton::clicked,  this, &MainWindow::handleLogin);
    connect(btnShowPass,  &QPushButton::toggled,  this, &MainWindow::togglePasswordVisibility);
    connect(inputPassword,&QLineEdit::returnPressed, this, &MainWindow::handleLogin);
    connect(inputEmail,   &QLineEdit::returnPressed, this, &MainWindow::handleLogin);
}

void MainWindow::togglePasswordVisibility(bool checked)
{
    inputPassword->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    btnShowPass->setText(checked ? "X" : "O");
}

void MainWindow::handleLogin()
{
    QString email    = inputEmail->text().trimmed();
    QString password = inputPassword->text();

    if (email.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "Peringatan", "Email dan password tidak boleh kosong!");
        return;
    }
    if (!daftarAkun.contains(email)) {
        QMessageBox::critical(this, "Login Gagal", "Email tidak terdaftar!");
        return;
    }
    if (daftarAkun[email].password != password) {
        QMessageBox::critical(this, "Login Gagal", "Password salah!");
        return;
    }

    InventarisWindow *inv = new InventarisWindow(daftarAkun[email].role, this);
    inv->show();
    this->hide();
}