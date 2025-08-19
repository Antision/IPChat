#pragma once
#include "pch.h"
#include "Talker.h"
extern Session* dbConn; //数据库连接句柄
extern Schema* ipchat;
extern Table* users;
extern Table* friendships;
extern Table* group_member;
extern Table* groups;
extern Table* chat_messages;

// 检测账号是否存在和密码是否正确,账号不存在返回-1,密码错误返回-2
int login(std::string account, std::string password);

int regist(std::string account, std::string password);

//向客户端发送好友列表
int parseFriends(const Talker& clientSocket, const std::string& account);

int parseGroups(const Talker& talker, const std::string& account);

int parseGroupMessages(const Talker& talker, const std::string& group_id);

int parseMessages(const Talker& talker, const std::string& account);

int sendMessage(const std::string & sender, const std::string & reciver, const std::string& content, bool isgroup);

