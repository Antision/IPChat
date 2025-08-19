#ifndef ENGLISHLINEEDIT_H
#define ENGLISHLINEEDIT_H

#include "pch.h"
class EnglishLineEdit : public QLineEdit
{
    Q_OBJECT
public:
    EnglishLineEdit(QWidget *parent = nullptr) : QLineEdit(parent) {}

protected:
    void focusInEvent(QFocusEvent *event) override
    {
        QLineEdit::focusInEvent(event);
#ifdef Q_OS_WIN
        // // 切换到英语（美国）输入法
        // HKL hkl = LoadKeyboardLayoutW(L"00000409", KLF_ACTIVATE); // 00000409 = 英语(美国)
        // if (hkl)
        //     ActivateKeyboardLayout(hkl, KLF_SETFORPROCESS);


        // 按下 Shift
        keybd_event(VK_SHIFT, 0, 0, 0);
        // 松开 Shift
        keybd_event(VK_SHIFT, 0, KEYEVENTF_KEYUP, 0);
#endif
    }
};
#endif // ENGLISHLINEEDIT_H
