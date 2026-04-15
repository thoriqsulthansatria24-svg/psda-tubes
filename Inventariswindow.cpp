#include "inventariswindow.h"
#include <QInputDialog>
#include <QMessageBox>
#include <QFileDialog>
#include <QGraphicsDropShadowEffect>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QSet>
#include <algorithm>
#include <QEnterEvent>

// ═══════════════════════════════════════════════════════
//  STYLESHEET
// ═══════════════════════════════════════════════════════
static const QString QSS_INV = R"(
QMainWindow { background: #0B0D1A; }
QWidget#central  { background: transparent; }
QWidget#bodyArea { background: transparent; }

QFrame#header {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #6C63FF,stop:1 #3ECFCF);
    border-radius: 0;
}
QLabel#lbTitle { font-size: 20px; font-weight: 800; color: #fff; background: transparent; }
QLabel#lbSub   { font-size: 11px; color: rgba(255,255,255,.65); background: transparent; }
QLabel#lbBadge {
    background: rgba(0,0,0,.25);
    color: #fff; font-size: 10px; font-weight: 700;
    border-radius: 10px; padding: 3px 12px; letter-spacing: 1px;
}
QFrame#statCard { background: rgba(0,0,0,.22); border-radius: 10px; }
QLabel#statNum  { font-size: 20px; font-weight: 800; color: #fff; background: transparent; }
QLabel#statLbl  { font-size: 10px; color: rgba(255,255,255,.6); background: transparent; }

QFrame#searchFrame {
    background: #12152A;
    border: 1px solid #1E2245;
    border-radius: 11px;
}
QLineEdit#searchBox {
    background: transparent;
    border: none;
    font-size: 13px;
    color: #9CA3AF;
    padding: 0;
}
QLineEdit#searchBox:focus { color: #C0C8E8; }

QScrollArea { background: transparent; border: none; }
QScrollBar:vertical {
    background: #12152A; width: 5px; border-radius: 3px;
}
QScrollBar::handle:vertical {
    background: #2A3060; border-radius: 3px; min-height: 30px;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }

QPushButton#btnTambah {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #6C63FF,stop:1 #3ECFCF);
    color: #fff; font-size: 13px; font-weight: 700;
    border: none; border-radius: 11px; padding: 11px;
}
QPushButton#btnTambah:hover {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #7D75FF,stop:1 #50E0E0);
}
QPushButton#btnTambah:pressed {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #5A52EE,stop:1 #2EC0C0);
}
QPushButton#btnHapus {
    background: #12152A; color: #6B7280; font-size: 13px; font-weight: 600;
    border: 1px solid #1E2245; border-radius: 11px; padding: 11px;
}
QPushButton#btnHapus:hover {
    background: rgba(239,68,68,.15); color: #EF4444;
    border-color: rgba(239,68,68,.4);
}
QPushButton#btnEdit {
    background: #12152A; color: #6B7280; font-size: 13px; font-weight: 600;
    border: 1px solid #1E2245; border-radius: 11px; padding: 11px;
}
QPushButton#btnEdit:hover {
    background: rgba(108,99,255,.15); color: #8B83FF;
    border-color: rgba(108,99,255,.4);
}
QPushButton#btnKembali {
    background: transparent; color: #333B5A; font-size: 12px; font-weight: 600;
    border: 1px solid #1A1E3A; border-radius: 11px; padding: 9px;
}
QPushButton#btnKembali:hover {
    color: #9CA3AF; border-color: #2A3060; background: #12152A;
}
)";

// ═══════════════════════════════════════════════════════
//  BARANG CARD
// ═══════════════════════════════════════════════════════
static const QStringList BG_COLORS = {
    "#16203A","#0F2020","#201A0F","#200F1A","#0F1E20","#1A0F20"
};
static const QStringList ICON_LIST = {
    " "," "," "," "," "," "," "," "
};
static const QStringList DOT_COLORS = {
    "#6C63FF","#3ECFCF","#F59E0B","#EF4444",
    "#10B981","#EC4899","#8B5CF6","#F97316"
};

BarangCard::BarangCard(const Barang &b, int index, QWidget *parent)
    : QFrame(parent), idx(index), isSelected(false)
{
    setFixedSize(190, 148);
    setCursor(Qt::PointingHandCursor);
    applyStyle(false, false);

    QVBoxLayout *vl = new QVBoxLayout(this);
    vl->setContentsMargins(0, 0, 0, 0);
    vl->setSpacing(0);

    // Area gambar / placeholder
    QLabel *imgArea = new QLabel();
    imgArea->setFixedHeight(86);
    imgArea->setAlignment(Qt::AlignCenter);

    if (!b.imagePath.isEmpty()) {
        QPixmap px(b.imagePath);
        if (!px.isNull()) {
            QPixmap scaled = px.scaled(190, 86,
                                       Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            QPixmap cropped(190, 86);
            cropped.fill(Qt::transparent);
            QPainter painter(&cropped);
            painter.setRenderHint(QPainter::Antialiasing);
            QPainterPath path;
            path.addRoundedRect(0, 0, 190, 86, 12, 12);
            painter.setClipPath(path);
            int ox = (scaled.width()  - 190) / 2;
            int oy = (scaled.height() - 86)  / 2;
            painter.drawPixmap(-ox, -oy, scaled);
            imgArea->setPixmap(cropped);
        }
    } else {
        imgArea->setStyleSheet(
            "background:" + BG_COLORS[index % BG_COLORS.size()] +
            ";border-radius:12px 12px 0 0;font-size:30px;"
            );
        imgArea->setText(ICON_LIST[index % ICON_LIST.size()]);
    }

    // Info bawah
    QFrame *infoBox = new QFrame();
    infoBox->setStyleSheet("background:#13162B;border-radius:0 0 12px 12px;");

    QVBoxLayout *il = new QVBoxLayout(infoBox);
    il->setContentsMargins(10, 7, 10, 9);
    il->setSpacing(4);

    namaLabel = new QLabel(b.nama);
    namaLabel->setStyleSheet("font-size:13px;font-weight:700;color:#E2E6F3;background:transparent;");
    namaLabel->setMaximumWidth(170);

    QHBoxLayout *qRow = new QHBoxLayout();
    qRow->setSpacing(6);

    jumlahLabel = new QLabel("Stok: " + QString::number(b.jumlah) + " unit");
    jumlahLabel->setStyleSheet("font-size:11px;color:#555B78;background:transparent;");

    QLabel *dot = new QLabel();
    dot->setFixedSize(9, 9);
    dot->setStyleSheet(
        "background:" + DOT_COLORS[index % DOT_COLORS.size()] + ";border-radius:5px;"
        );

    qRow->addWidget(jumlahLabel);
    qRow->addStretch();
    qRow->addWidget(dot);

    il->addWidget(namaLabel);
    il->addLayout(qRow);

    vl->addWidget(imgArea);
    vl->addWidget(infoBox);
}

void BarangCard::applyStyle(bool hover, bool sel)
{
    QString border = sel
                         ? "1.5px solid #6C63FF"
                         : (hover ? "1px solid #2A3060" : "1px solid #1E2245");
    QString bg = sel ? "#16193A" : "#13162B";
    setStyleSheet("QFrame{background:" + bg + ";border:" + border + ";border-radius:12px;}");
}

void BarangCard::setSelected(bool s)
{
    isSelected = s;
    applyStyle(false, s);
}

void BarangCard::mousePressEvent(QMouseEvent *event)
{
    Q_UNUSED(event);
    emit cardClicked(idx);
}

void BarangCard::enterEvent(QEnterEvent *event)
{
    Q_UNUSED(event);
    if (!isSelected) applyStyle(true, false);
}

void BarangCard::leaveEvent(QEvent *event)
{
    Q_UNUSED(event);
    applyStyle(false, isSelected);
}
// ═══════════════════════════════════════════════════════
//  INVENTARIS WINDOW
// ═══════════════════════════════════════════════════════
InventarisWindow::InventarisWindow(const QString &role, QWidget *parent)
    : QMainWindow(parent)
    , userRole(role)
    , selectedIndex(-1)
    , central(nullptr)
    , labelTotal(nullptr), labelKategori(nullptr), labelStokRendah(nullptr)
    , searchBox(nullptr)
    , gridContainer(nullptr), gridLayout(nullptr), scrollArea(nullptr)
    , btnTambah(nullptr), btnHapus(nullptr), btnEdit(nullptr), btnKembali(nullptr)
{
    setWindowTitle("Sistem Inventaris");
    setMinimumSize(500, 660);
    resize(580, 700);
    setStyleSheet(QSS_INV);
    setupUI();
    setupByRole();
}

void InventarisWindow::setupUI()
{
    central = new QWidget(this);
    central->setObjectName("central");
    setCentralWidget(central);

    QVBoxLayout *rootLayout = new QVBoxLayout(central);
    rootLayout->setSpacing(0);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    // ── HEADER ──────────────────────────────────────────
    QFrame *header = new QFrame();
    header->setObjectName("header");
    header->setFixedHeight(118);

    QVBoxLayout *hl = new QVBoxLayout(header);
    hl->setContentsMargins(24, 16, 24, 12);
    hl->setSpacing(8);

    QHBoxLayout *topRow = new QHBoxLayout();

    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);

    QLabel *lbTitle = new QLabel("📦  Inventaris");
    lbTitle->setObjectName("lbTitle");

    QLabel *lbSub = new QLabel("Sistem Manajemen Barang");
    lbSub->setObjectName("lbSub");

    titleCol->addWidget(lbTitle);
    titleCol->addWidget(lbSub);

    QString roleText = (userRole == "admin") ? "ADMIN" : "USER";
    QLabel *lbBadge = new QLabel(roleText);
    lbBadge->setObjectName("lbBadge");
    lbBadge->setFixedHeight(24);
    lbBadge->setAlignment(Qt::AlignCenter);

    topRow->addLayout(titleCol);
    topRow->addStretch();
    topRow->addWidget(lbBadge, 0, Qt::AlignTop);

    // Stat bar
    QHBoxLayout *statRow = new QHBoxLayout();
    statRow->setSpacing(8);

    auto makeStatCard = [&](const QString &num, const QString &lbl,
                            QLabel *&numRef) -> QFrame*
    {
        QFrame *f = new QFrame();
        f->setObjectName("statCard");
        QVBoxLayout *fl = new QVBoxLayout(f);
        fl->setContentsMargins(12, 6, 12, 8);
        fl->setSpacing(1);
        numRef = new QLabel(num);
        numRef->setObjectName("statNum");
        QLabel *ll = new QLabel(lbl);
        ll->setObjectName("statLbl");
        fl->addWidget(numRef);
        fl->addWidget(ll);
        return f;
    };

    statRow->addWidget(makeStatCard("0", "Total Barang", labelTotal));
    statRow->addWidget(makeStatCard("0", "Kategori",     labelKategori));
    statRow->addWidget(makeStatCard("0", "Stok Rendah",  labelStokRendah));

    hl->addLayout(topRow);
    hl->addLayout(statRow);

    rootLayout->addWidget(header);

    // ── BODY ────────────────────────────────────────────
    QWidget *body = new QWidget();
    body->setObjectName("bodyArea");
    QVBoxLayout *bl = new QVBoxLayout(body);
    bl->setContentsMargins(20, 16, 20, 16);
    bl->setSpacing(12);

    // Search
    QFrame *searchFrame = new QFrame();
    searchFrame->setObjectName("searchFrame");
    searchFrame->setFixedHeight(44);

    QHBoxLayout *srl = new QHBoxLayout(searchFrame);
    srl->setContentsMargins(12, 0, 12, 0);
    srl->setSpacing(8);

    QLabel *searchIcon = new QLabel("🔍");
    searchIcon->setStyleSheet("font-size:14px;background:transparent;border:none;");

    searchBox = new QLineEdit();
    searchBox->setObjectName("searchBox");
    searchBox->setPlaceholderText("Cari nama barang...");

    srl->addWidget(searchIcon);
    srl->addWidget(searchBox);
    bl->addWidget(searchFrame);

    // Section label
    QLabel *secLbl = new QLabel("Daftar Barang");
    secLbl->setStyleSheet("font-size:13px;font-weight:700;color:#555B78;background:transparent;");
    bl->addWidget(secLbl);

    // Grid scroll
    scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    gridContainer = new QWidget();
    gridContainer->setStyleSheet("background:transparent;");
    gridLayout = new QGridLayout(gridContainer);
    gridLayout->setSpacing(12);
    gridLayout->setContentsMargins(0, 0, 0, 0);
    gridLayout->setAlignment(Qt::AlignTop);

    scrollArea->setWidget(gridContainer);
    bl->addWidget(scrollArea, 1);

    // Tombol aksi
    QHBoxLayout *btnRow = new QHBoxLayout();
    btnRow->setSpacing(8);

    btnTambah = new QPushButton("＋  Tambah Barang");
    btnHapus  = new QPushButton("✕  Hapus");
    btnEdit   = new QPushButton("✎  Edit");

    btnTambah->setObjectName("btnTambah");
    btnHapus->setObjectName("btnHapus");
    btnEdit->setObjectName("btnEdit");

    for (auto *b : {btnTambah, btnHapus, btnEdit}) {
        b->setFixedHeight(44);
        b->setCursor(Qt::PointingHandCursor);
    }

    btnRow->addWidget(btnTambah, 3);
    btnRow->addWidget(btnEdit,   2);
    btnRow->addWidget(btnHapus,  2);
    bl->addLayout(btnRow);

    btnKembali = new QPushButton("←  Kembali ke Login");
    btnKembali->setObjectName("btnKembali");
    btnKembali->setFixedHeight(38);
    btnKembali->setCursor(Qt::PointingHandCursor);
    bl->addWidget(btnKembali);

    rootLayout->addWidget(body, 1);

    connect(btnTambah,  &QPushButton::clicked,      this, &InventarisWindow::tambahBarang);
    connect(btnHapus,   &QPushButton::clicked,      this, &InventarisWindow::hapusBarang);
    connect(btnEdit,    &QPushButton::clicked,      this, &InventarisWindow::editBarang);
    connect(btnKembali, &QPushButton::clicked,      this, &InventarisWindow::handleKembali);
    connect(searchBox,  &QLineEdit::textChanged,    this, &InventarisWindow::onSearchChanged);
}

void InventarisWindow::setupByRole()
{
    if (userRole != "admin") {
        btnTambah->setVisible(false);
        btnHapus->setVisible(false);
        btnEdit->setVisible(false);
    }
}

// ═══════════════════════════════════════════════════════
//  PILIH GAMBAR
// ═══════════════════════════════════════════════════════
void InventarisWindow::pilihGambar(QString &outPath)
{
    QString path = QFileDialog::getOpenFileName(
        this, "Pilih Gambar Barang", QString(),
        "Gambar (*.png *.jpg *.jpeg *.bmp *.gif *.webp)"
        );
    outPath = path;
}

// ═══════════════════════════════════════════════════════
//  TAMBAH
// ═══════════════════════════════════════════════════════
void InventarisWindow::tambahBarang()
{
    bool ok;
    QString nama = QInputDialog::getText(
        this, "Tambah Barang", "Nama barang:",
        QLineEdit::Normal, QString(), &ok);
    if (!ok || nama.trimmed().isEmpty()) return;
    nama = nama.trimmed();

    for (const Barang &b : daftarBarang) {
        if (b.nama.toLower() == nama.toLower()) {
            QMessageBox::warning(this, "Duplikat",
                                 "Barang \"" + nama + "\" sudah ada!");
            return;
        }
    }

    int jumlah = QInputDialog::getInt(
        this, "Tambah Barang", "Jumlah:", 1, 1, 99999, 1, &ok);
    if (!ok) return;

    QString imgPath;
    QMessageBox::StandardButton res = QMessageBox::question(
        this, "Gambar Barang",
        "Ingin menambahkan gambar untuk barang ini?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (res == QMessageBox::Yes) pilihGambar(imgPath);

    daftarBarang.append(Barang(nama, jumlah, imgPath));
    bubbleSortBarang();
    refreshGrid();
    updateStatBar();
}

// ═══════════════════════════════════════════════════════
//  HAPUS
// ═══════════════════════════════════════════════════════
void InventarisWindow::hapusBarang()
{
    if (selectedIndex < 0) {
        QMessageBox::warning(this, "Peringatan", "Pilih barang terlebih dahulu!");
        return;
    }
    QMessageBox::StandardButton res = QMessageBox::question(
        this, "Konfirmasi Hapus",
        "Hapus barang \"" + daftarBarang[selectedIndex].nama + "\"?",
        QMessageBox::Yes | QMessageBox::No);
    if (res != QMessageBox::Yes) return;

    daftarBarang.removeAt(selectedIndex);
    selectedIndex = -1;
    refreshGrid();
    updateStatBar();
}

// ═══════════════════════════════════════════════════════
//  EDIT
// ═══════════════════════════════════════════════════════
void InventarisWindow::editBarang()
{
    if (selectedIndex < 0) {
        QMessageBox::warning(this, "Peringatan", "Pilih barang terlebih dahulu!");
        return;
    }
    Barang &b = daftarBarang[selectedIndex];
    bool ok;

    QString namaBaru = QInputDialog::getText(
        this, "Edit Barang", "Nama baru:",
        QLineEdit::Normal, b.nama, &ok);
    if (!ok || namaBaru.trimmed().isEmpty()) return;

    int jumlahBaru = QInputDialog::getInt(
        this, "Edit Barang", "Jumlah baru:",
        b.jumlah, 1, 99999, 1, &ok);
    if (!ok) return;

    QString imgPath = b.imagePath;
    QMessageBox::StandardButton res = QMessageBox::question(
        this, "Gambar Barang",
        b.imagePath.isEmpty()
            ? "Ingin menambahkan gambar untuk barang ini?"
            : "Ingin mengganti gambar barang ini?",
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
    if (res == QMessageBox::Cancel) return;
    if (res == QMessageBox::Yes)    pilihGambar(imgPath);

    b.nama      = namaBaru.trimmed();
    b.jumlah    = jumlahBaru;
    b.imagePath = imgPath;

    selectedIndex = -1;
    bubbleSortBarang();
    refreshGrid();
    updateStatBar();
}

// ═══════════════════════════════════════════════════════
//  SORT
// ═══════════════════════════════════════════════════════
void InventarisWindow::bubbleSortBarang()//nah ini bubble short
{
    int n = daftarBarang.size();
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - i - 1; j++)
            if (daftarBarang[j].nama.toLower() > daftarBarang[j+1].nama.toLower())
                std::swap(daftarBarang[j], daftarBarang[j+1]);
}

// ═══════════════════════════════════════════════════════
//  REFRESH GRID
// ═══════════════════════════════════════════════════════
void InventarisWindow::refreshGrid()
{
    // Hapus semua kartu lama
    for (BarangCard *c : kartuList) c->deleteLater();
    kartuList.clear();

    // Kosongkan grid layout
    QLayoutItem *item;
    while ((item = gridLayout->takeAt(0)) != nullptr) delete item;

    if (daftarBarang.isEmpty()) {
        QLabel *empty = new QLabel("Belum ada barang.\nTekan  ＋ Tambah Barang  untuk memulai.");
        empty->setAlignment(Qt::AlignCenter);
        empty->setStyleSheet("color:#333B5A;font-size:13px;font-weight:500;background:transparent;");
        empty->setWordWrap(true);
        gridLayout->addWidget(empty, 0, 0, 1, 2);
        return;
    }

    const int COLS = 2;
    for (int i = 0; i < daftarBarang.size(); i++) {
        BarangCard *card = new BarangCard(daftarBarang[i], i, gridContainer);
        connect(card, &BarangCard::cardClicked,
                this, &InventarisWindow::onCardClicked);
        gridLayout->addWidget(card, i / COLS, i % COLS);
        kartuList.append(card);
    }
}

// ═══════════════════════════════════════════════════════
//  UPDATE STAT BAR
// ═══════════════════════════════════════════════════════
void InventarisWindow::updateStatBar()
{
    labelTotal->setText(QString::number(daftarBarang.size()));

    QSet<QChar> cats;
    int stokRendah = 0;
    for (const Barang &b : daftarBarang) {
        if (!b.nama.isEmpty()) cats.insert(b.nama[0].toUpper());
        if (b.jumlah <= 5) stokRendah++;
    }
    labelKategori->setText(QString::number(cats.size()));
    labelStokRendah->setText(QString::number(stokRendah));
}

// ═══════════════════════════════════════════════════════
//  SELEKSI KARTU
// ═══════════════════════════════════════════════════════
void InventarisWindow::onCardClicked(int index)
{
    for (BarangCard *c : kartuList) c->setSelected(false);

    if (selectedIndex == index) {
        selectedIndex = -1;
        return;
    }
    selectedIndex = index;
    if (index >= 0 && index < kartuList.size())
        kartuList[index]->setSelected(true);
}

// ═══════════════════════════════════════════════════════
//  SEARCH
// ═══════════════════════════════════════════════════════
void InventarisWindow::onSearchChanged(const QString &teks)
{
    QString q = teks.trimmed().toLower();
    for (int i = 0; i < kartuList.size(); i++) {
        bool match = q.isEmpty() ||
                     daftarBarang[i].nama.toLower().contains(q);
        kartuList[i]->setVisible(match);
    }
}

// ═══════════════════════════════════════════════════════
//  KEMBALI
// ═══════════════════════════════════════════════════════
void InventarisWindow::handleKembali()
{
    if (parentWidget()) parentWidget()->show();
    this->close();
}