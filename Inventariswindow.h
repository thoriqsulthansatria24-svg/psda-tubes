#pragma once
#include <QMainWindow>
#include <QWidget>
#include <QFrame>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QList>
#include <QString>
#include <QStringList>
#include <QPixmap>
#include <QMouseEvent>
#include <QEnterEvent>

// ─────────────────────────────────────────────
//  Struct data barang
// ─────────────────────────────────────────────
struct Barang {
    QString nama;
    int     jumlah;
    QString imagePath;

    Barang() : jumlah(0) {}
    Barang(const QString &n, int j, const QString &img = QString()) //bubble sort kayaknya
        : nama(n), jumlah(j), imagePath(img) {}
};

// ─────────────────────────────────────────────
//  Widget kartu satu barang
// ─────────────────────────────────────────────
class BarangCard : public QFrame
{
    Q_OBJECT
public:
    explicit BarangCard(const Barang &b, int index, QWidget *parent = nullptr);
    void setSelected(bool selected);
    int  getIndex() const { return idx; }

signals:
    void cardClicked(int index);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void applyStyle(bool hover, bool sel);

    int     idx;
    bool    isSelected;
    QLabel *namaLabel;
    QLabel *jumlahLabel;
};

// ─────────────────────────────────────────────
//  Jendela inventaris
// ─────────────────────────────────────────────
class InventarisWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit InventarisWindow(const QString &role, QWidget *parent = nullptr);

private slots:
    void tambahBarang();
    void hapusBarang();
    void editBarang();
    void handleKembali();
    void onCardClicked(int index);
    void onSearchChanged(const QString &teks);

private:
    void setupUI();
    void setupByRole();
    void bubbleSortBarang();
    void refreshGrid();
    void updateStatBar();
    void pilihGambar(QString &outPath);

    QString     userRole;
    int         selectedIndex;

    QWidget     *central;
    QLabel      *labelTotal;
    QLabel      *labelKategori;
    QLabel      *labelStokRendah;
    QLineEdit   *searchBox;
    QWidget     *gridContainer;
    QGridLayout *gridLayout;
    QScrollArea *scrollArea;
    QPushButton *btnTambah;
    QPushButton *btnHapus;
    QPushButton *btnEdit;
    QPushButton *btnKembali;

    QList<Barang>      daftarBarang;
    QList<BarangCard*> kartuList;
};