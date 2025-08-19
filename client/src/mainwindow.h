#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "user.h"
#include "chatsession.h"
#include "chatlistview.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class VideoChatWindow;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    ChatSession* session=nullptr;
    ChatObjModel* chatobjModel;
    MessageItemDelegate* messageDelegate;
    void appendChatObj(ChatObj*user){
        chatobjModel->append(user);
    }
    MessageModel*msgModel;
    VideoChatWindow* videoChatWindow=nullptr;
    Ui::MainWindow *ui;

    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void parseCommand(QString &str);
    void reciveDataFromClient(QVector<QString> buffer={});
    void connectSession(ChatSession*in_session){
        session = in_session;
        messageDelegate->me=session->me;
        connect(&in_session->socket,&QTcpSocket::readyRead,this,[this](){reciveDataFromClient();});
    };
    void on_select(const QItemSelection& selected, const QItemSelection& deselected);
    void on_videoChatRecived(QString sender, quint32 ip, quint16 port);
    void on_videoChatSend();
    void updateButtonPosition();//用于在滑动聊天对象表时,更新消息提醒按钮的位置
    void startVideoChat(ChatObj* chater, quint32 ip, quint16 port);
public slots:
    void on_addChat_button_clicked();
    void on_sendButton_clicked();
    void on_videoChatButton_clicked();
    void addChatObj(QString account,bool is_group);
private:
    QPushButton* videoChatButton;//视频通话按钮(设为成员是因为需要在on_videoChatRecived方法中获取其坐标)
    QModelIndex notifyIndex;//新消息提示的发送者索引
    QPushButton* notifyButton;//消息提示按钮
    QLabel* hintLabel;//消息提示特效
};
#endif // MAINWINDOW_H
