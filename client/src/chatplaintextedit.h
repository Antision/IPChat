#ifndef CHATPLAINTEXTEDIT_H
#define CHATPLAINTEXTEDIT_H
#include "pch.h"
class ChatPlainTextEdit : public QPlainTextEdit
{
    Q_OBJECT
public:
    explicit ChatPlainTextEdit(QWidget *parent = nullptr){

    };
    void keyPressEvent(QKeyEvent *e)override{
        if(e->key()==Qt::Key_Return||e->key()==Qt::Key_Enter){
            if(e->modifiers()&Qt::ShiftModifier)
                return QPlainTextEdit::keyPressEvent(e);
            else{
                emit onEnterClicked();
                return e->accept();
            }
        }else
            return QPlainTextEdit::keyPressEvent(e);
    }
signals:
    void onEnterClicked();//按下回车键触发,发送消息
};

#endif // CHATPLAINTEXTEDIT_H
