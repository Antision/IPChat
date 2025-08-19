#include "loginwindow.h"
#include "chatsession.h"
#include "ui_loginwindow.h"
#include "threadpool.h"
#include "func.h"
#include "pch.h"
LoginWindow::LoginWindow(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LoginWindow)
{
    ui->setupUi(this);

    QRegularExpression ipRegex("^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.){3}"
                    "(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$");
    QRegularExpressionValidator *ipValidator = new QRegularExpressionValidator(ipRegex, this);
    ui->serverLineEdit->setValidator(ipValidator);
    // ui->verticalLayout->insertWidget(ui->verticalLayout->count()-2,errmsg);
    // errmsg->setObjectName("errmsg");
    // ui->errmsgLabel->hide();
}

LoginWindow::~LoginWindow()
{
    delete ui;
}

MainWindow *LoginWindow::showMainwindow(){
    MainWindow* chatWindow = new MainWindow{};
    SetDarkModeForWindow(reinterpret_cast<HWND>(chatWindow->winId()),true);
    chatWindow->show();
    hide();
    return chatWindow;
}

void LoginWindow::on_loginButton_clicked(){
    QString ip = ui->serverLineEdit->text();
    if(ip.isEmpty())
        ip="127.0.0.1";
    QString account = ui->accountLineEdit->text();
    QString password = ui->passwordLineEdit->text();
    if(serverSocket.connectServer(ip,36036)){
        serverSocket.send(QString("-L%1;%2\n").arg(account).arg(password));
        QVector<QString> ret = serverSocket.get(true);
        if(ret.empty())
            showErr("Server response timeout");
        else if(ret[0].startsWith("-*"))
            showErr(ret[0]);
        else{
            // thread_pool.add(reciveDataFromClient,ret,&serverSocket,showMainwindow()->chatobjModel);
            serverSocket.me=new User{false,account,""};
            MainWindow* mw = showMainwindow();
            mw->connectSession(&serverSocket);
            for(QString str:ret)
                mw->parseCommand(str);
        }
    }

}

void LoginWindow::showErr(const QString& errinfo){
    ui->errmsgLabel->show();
    ui->errmsgLabel->setText(errinfo);
}


void LoginWindow::on_registerButton_clicked()
{
    QString ip = ui->serverLineEdit->text();
    if(ip.isEmpty())
        ip="127.0.0.1";
    QString account = ui->accountLineEdit->text();
    QString password = ui->passwordLineEdit->text();
    if(serverSocket.connectServer(ip,36036)){
        serverSocket.send(QString("-R%1;%2\n").arg(account).arg(password));
        QVector<QString> ret = serverSocket.get(true);
        if(ret.empty())
            showErr("Server response timeout");
        else if(ret[0].startsWith("-*"))
            showErr(ret[0]);
        else{
            serverSocket.me=new User{false,account,""};
            MainWindow* mw = showMainwindow();
            mw->connectSession(&serverSocket);
            mw->reciveDataFromClient(ret);
            // thread_pool.add(reciveDataFromClient,ret,&serverSocket,showMainwindow()->chatobjModel);
        }
    }
}

