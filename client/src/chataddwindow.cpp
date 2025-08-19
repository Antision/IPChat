#include "chataddwindow.h"
#include "ui_chataddwindow.h"

ChatAddWindow::ChatAddWindow(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ChatAddWindow)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
}

ChatAddWindow::~ChatAddWindow()
{
    delete ui;
}

void ChatAddWindow::on_add_button_clicked()
{
    QString friend_acc = ui->id_lineEdit->text();
    bool ifgroup = ui->isgroup_checkBox->isChecked();
    QString req = QString("%1%2;%3\n").arg(ifgroup?QString("-G"):QString("-F")).arg(session->me->id).arg(friend_acc);
    session->send(req);
    emit addChatObj(friend_acc,ifgroup);
    this->deleteLater();
}

