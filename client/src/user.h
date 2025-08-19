#ifndef USER_H
#define USER_H
#include "pch.h"
#include "message.h"
class User;

class ChatObj {public:
    ChatObj(bool in_isgroup,QString in_id,QString in_name)
        :is_group(in_isgroup),id(in_id),name(in_name){
    }
    bool is_group;//group:true user:false
    QString id;
    QString name;
    std::set<Message*,decltype([](Message*a,Message*b)->bool {return a->timestamp<b->timestamp;})> chatHistory;
};
class User:public ChatObj{public:
    using ChatObj::ChatObj;
    QList<std::shared_ptr<User>> friends;
};
class Group:public ChatObj{public:
    using ChatObj::ChatObj;
    QList<std::shared_ptr<User>> members;
};
#endif // USER_H
