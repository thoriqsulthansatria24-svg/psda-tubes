#pragma once
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFrame>

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void handleLogin();
    void togglePasswordVisibility(bool checked);

private:
    void setupUI();

    QWidget     *central;
    QLabel      *labelJudul;
    QLineEdit   *inputEmail;
    QLineEdit   *inputPassword;
    QPushButton *btnLogin;
    QPushButton *btnShowPass;
};