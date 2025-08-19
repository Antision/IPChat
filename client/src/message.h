#ifndef MESSAGE_H
#define MESSAGE_H
#include "pch.h"
class Message
{
public:
    QString sender;
    QString reciver;
    QString content;
    long long timestamp;
    bool is_group;
    int state;//0.发送成功 -1.发送中 -2.发送失败
};

#endif // MESSAGE_H
