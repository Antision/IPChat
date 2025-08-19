#ifndef CHATADDWINDOW_H
#define CHATADDWINDOW_H

#include <QWidget>
#include "chatsession.h"
namespace Ui {
class ChatAddWindow;
}
//在点击左上方的add按钮后,弹出来的用于搜索和添加好友的窗口
class ChatAddWindow : public QWidget
{
    Q_OBJECT

public:
    ChatSession*session;
    explicit ChatAddWindow(QWidget *parent = nullptr);
    ~ChatAddWindow();
signals:
    void addChatObj(QString id,bool is_group);
private slots:
    void on_add_button_clicked();

private:
    Ui::ChatAddWindow *ui;
};

#endif // CHATADDWINDOW_H
