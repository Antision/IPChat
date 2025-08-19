#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include "pch.h"
#include "mainwindow.h"

namespace Ui {
class LoginWindow;
}

class LoginWindow : public QWidget
{
    Q_OBJECT

public:
    explicit LoginWindow(QWidget *parent = nullptr);
    ~LoginWindow();
    // QLabel*errmsg = new QLabel;

    MainWindow* showMainwindow();
private slots:
    void on_loginButton_clicked();
    void showErr(const QString& errinfo);
    void on_registerButton_clicked();

private:
    Ui::LoginWindow *ui;
};

#endif // LOGINWINDOW_H
