#include "inventariswindow.h"
#include <QInputDialog>
#include <QMessageBox>
#include <QFileDialog>
#include <QGraphicsDropShadowEffect>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QEnterEvent>
#include <QSet>
#include <algorithm>

// ═══════════════════════════════════════════════════════
//  BARANG CARD LOGIC
// ═══════════════════════════════════════════════════════

BarangCard::BarangCard(const Barang &b, int index, QWidget *parent)
    : QFrame(parent), idx(index), isSelected(false)
{
    setFixedSize(190, 148);
    setCursor(Qt::PointingHandCursor);

    QVBoxLayout *vl = new QVBoxLayout(this);
    vl->setContentsMargins(0, 0, 0, 0);

    QLabel *img = new QLabel();
    img->setAlignment(Qt::AlignCenter);
    img->setFixedHeight(80);

    if (!b.imagePath.isEmpty()) {
        QPixmap px(b.imagePath);
        if (!px.isNull())
            img->setPixmap(px.scaled(180, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        img->setText("📦");
    }

    namaLabel = new QLabel(b.nama);
    jumlahLabel = new QLabel("Stok: " + QString::number(b.jumlah));

    vl->addWidget(img);
    vl->addWidget(namaLabel);
    vl->addWidget(jumlahLabel);

    applyStyle(false, false);
}

void BarangCard::applyStyle(bool hover, bool sel)
{
    QString border = sel ? "2px solid #6C63FF"
                         : (hover ? "1px solid #2A3060" : "1px solid #1E2245");

    setStyleSheet("QFrame{background:#13162B;border:" + border + ";border-radius:10px;}");
}

void BarangCard::setSelected(bool s)
{
    isSelected = s;
    applyStyle(false, s);
}

// EVENT (FIX QT6)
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
//  INVENTARIS WINDOW LOGIC
// ═══════════════════════════════════════════════════════

InventarisWindow::InventarisWindow(const QString &role, QWidget *parent)
    : QMainWindow(parent), userRole(role), selectedIndex(-1)
{
    setupUI();
    setupByRole();
}

// ─────────────────────────────────────────────
// SETUP ROLE
// ─────────────────────────────────────────────
void InventarisWindow::setupByRole()
{
    if (userRole != "admin") {
        btnTambah->hide();
        btnHapus->hide();
        btnEdit->hide();
    }
}

// ─────────────────────────────────────────────
// PILIH GAMBAR
// ─────────────────────────────────────────────
void InventarisWindow::pilihGambar(QString &outPath)
{
    outPath = QFileDialog::getOpenFileName(
        this, "Pilih Gambar", "", "Images (*.png *.jpg *.jpeg)"
        );
}

// ─────────────────────────────────────────────
// TAMBAH BARANG
// ─────────────────────────────────────────────
void InventarisWindow::tambahBarang()
{
    bool ok;
    QString nama = QInputDialog::getText(this, "Tambah", "Nama:", QLineEdit::Normal, "", &ok);
    if (!ok || nama.isEmpty()) return;

    // CEK DUPLIKAT
    for (const Barang &b : daftarBarang) {
        if (b.nama.toLower() == nama.toLower()) {
            QMessageBox::warning(this, "Error", "Barang sudah ada!");
            return;
        }
    }

    int jumlah = QInputDialog::getInt(this, "Jumlah", "Jumlah:", 1, 1, 9999, 1, &ok);
    if (!ok) return;

    QString img;
    pilihGambar(img);

    daftarBarang.append(Barang(nama, jumlah, img));
    bubbleSortBarang();
    refreshGrid();
    updateStatBar();
}

// ─────────────────────────────────────────────
// HAPUS BARANG
// ─────────────────────────────────────────────
void InventarisWindow::hapusBarang()
{
    if (selectedIndex < 0) {
        QMessageBox::warning(this, "Error", "Pilih barang dulu!");
        return;
    }

    daftarBarang.removeAt(selectedIndex);
    selectedIndex = -1;

    refreshGrid();
    updateStatBar();
}

// ─────────────────────────────────────────────
// EDIT BARANG
// ─────────────────────────────────────────────
void InventarisWindow::editBarang()
{
    if (selectedIndex < 0) {
        QMessageBox::warning(this, "Error", "Pilih barang dulu!");
        return;
    }

    Barang &b = daftarBarang[selectedIndex];
    bool ok;

    QString nama = QInputDialog::getText(this, "Edit", "Nama:", QLineEdit::Normal, b.nama, &ok);
    if (!ok) return;

    int jumlah = QInputDialog::getInt(this, "Edit", "Jumlah:", b.jumlah, 1, 9999, 1, &ok);
    if (!ok) return;

    b.nama = nama;
    b.jumlah = jumlah;

    bubbleSortBarang();
    refreshGrid();
    updateStatBar();
}

// ─────────────────────────────────────────────
// SORT (BUBBLE SORT)
// ─────────────────────────────────────────────
void InventarisWindow::bubbleSortBarang()
{
    int n = daftarBarang.size();
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (daftarBarang[j].nama.toLower() > daftarBarang[j + 1].nama.toLower()) {
                std::swap(daftarBarang[j], daftarBarang[j + 1]);
            }
        }
    }
}

// ─────────────────────────────────────────────
// REFRESH GRID
// ─────────────────────────────────────────────
void InventarisWindow::refreshGrid()
{
    for (BarangCard *c : kartuList) c->deleteLater();
    kartuList.clear();

    QLayoutItem *item;
    while ((item = gridLayout->takeAt(0)) != nullptr)
        delete item;

    for (int i = 0; i < daftarBarang.size(); i++) {
        BarangCard *card = new BarangCard(daftarBarang[i], i, gridContainer);

        connect(card, &BarangCard::cardClicked,
                this, &InventarisWindow::onCardClicked);

        gridLayout->addWidget(card, i / 2, i % 2);
        kartuList.append(card);
    }
}

// ─────────────────────────────────────────────
// UPDATE STAT
// ─────────────────────────────────────────────
void InventarisWindow::updateStatBar()
{
    labelTotal->setText(QString::number(daftarBarang.size()));
}

// ─────────────────────────────────────────────
// PILIH CARD
// ─────────────────────────────────────────────
void InventarisWindow::onCardClicked(int index)
{
    for (auto *c : kartuList) c->setSelected(false);

    selectedIndex = index;
    kartuList[index]->setSelected(true);
}

// ─────────────────────────────────────────────
// SEARCH
// ─────────────────────────────────────────────
void InventarisWindow::onSearchChanged(const QString &text)
{
    QString q = text.toLower();

    for (int i = 0; i < kartuList.size(); i++) {
        bool match = daftarBarang[i].nama.toLower().contains(q);
        kartuList[i]->setVisible(match);
    }
}

// ─────────────────────────────────────────────
// KEMBALI
// ─────────────────────────────────────────────
void InventarisWindow::handleKembali()
{
    if (parentWidget()) parentWidget()->show();
    close();
}