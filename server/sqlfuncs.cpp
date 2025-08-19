#include "pch.h"
#include "sqlfuncs.h"
using namespace std;
Session* dbConn; //数据库连接句柄
Schema* ipchat;
Table* users;
Table* friendships;
Table* group_member;
Table* groups;
Table* chat_messages;

//map<string, Talker*> account_client_map;

//用户登录,账号错误返回-1,密码错误返回-2,成功返回0
int login(string account, string password) {
	RowResult rst = users->select("password").where("account= :acc").bind("acc", account).execute();
	if (rst.count() == 0) {
		return -1;
	}
	else if (string database_password = (*rst.begin())[0].get<string>(); database_password != password) {
		return -2;
	}
	return 0;
}
//注册账号,成功返回0,该函数不会判断账号是否存在,应该在调用前进行相关检测
int regist(string account, string password) {
	//std::string query =std::format("INSERT INTO users (account, password) VALUES ({}, {})",account,password);
	users->insert("account", "password").values(account, password).execute();
	return 0;
}


int parseFriends(const Talker& talker, const string& account) {
	RowResult rst = friendships->select("friend_account").where("user_account= :ua").bind("ua", account).execute();
	// 发送
	string sendmsg;
	for (Row row:rst) {
		sendmsg += string("+f") + row[0].get<string>() + "\n";
	}
	talker.send(sendmsg.c_str());
	return 0;
}
int parseGroups(const Talker& talker, const string& account) {
	//string query = "SELECT group_id FROM group_member WHERE member_account='" + account + '\'';
	string query("select member_account, group_id from group_member where group_member.group_id in(SELECT group_id FROM group_member WHERE member_account = '" + account + "') and member_account != '" + account + "'");
	RowResult rst = dbConn->sql(query).execute();

	string sendmsg;
	for (Row row : rst) {
		sendmsg += string("+g") + row[1].get<string>() + ";" + row[0].get<string>() + "\n";
	}
	talker.send(sendmsg.c_str());
	return 0;
}
int parseGroupMessages(const Talker& talker, const string& group_id) {
	RowResult rst = chat_messages->select("message_id", "sender_account", "receiver_id", "content", "UNIX_TIMESTAMP(`time`)", "is_group").where("receiver_id = :gid and is_group = true").bind("gid", group_id).execute();
	string sendmsg;
	for (Row row : rst) {
		 sendmsg += string("+b") + row[1].get<string>() + ';' + row[2].get<string>() + ';' + std::to_string(row[4].get<long long>()) + ';' + row[3].get<string>() + "\n";
	}
	talker.send(sendmsg.c_str());
	return 0;
}
int parseMessages(const Talker& talker, const string& account) {
	string query = std::format(R"(
SELECT   message_id,
  sender_account,
  receiver_id,
  content,
  UNIX_TIMESTAMP(`time`),
  is_group
FROM messages
WHERE
    sender_account = '{}'
   OR
    (is_group = true
        AND messages.receiver_id IN (SELECT group_id FROM group_member WHERE member_account = '{}')
        AND sender_account != '{}')
   OR
    (is_group = false
        AND messages.sender_account IN (SELECT friend_account FROM friendships WHERE user_account = '{}')
        AND messages.receiver_id = '{}')
)", account, account, account, account, account);
	RowResult rst = dbConn->sql(query).execute();
	string sendmsg;
	for (Row row : rst) {
		sendmsg += (row[5].get<bool>() == false ? string("+m") : string("+b")) + row[1].get<string>() + ';' + row[2].get<string>() + ';' + std::to_string(row[4].get<long long>()) + ';' + row[3].get<string>() + "\n";
	}
	talker.send(sendmsg.c_str());
	return 0;
}

extern std::map<string, Client*> account_client_map;
//给在线的用户同步消息
int sendMessage(const string& in_sender, const string& in_reciver, const string& content, bool isgroup) {
	
	auto now = std::chrono::system_clock::now();
	long long timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();

	if(!isgroup)
	{
		Client* reciver = account_client_map[in_reciver];
		if (reciver) {
			reciver->send(std::format("+m{};{};{};{}\n", in_sender, in_reciver, std::to_string(timestamp), content).c_str());
		}
	}
	else {
		RowResult rst = group_member->select("group_id").where("member_account = :ma").bind("ma", in_sender).execute();
		for (Row row : rst) {
			RowResult group_members = group_member->select("member_account").where("group_id = :gid and member_account!= :sd").bind("gid", row[0].get<string>()).bind("sd", in_sender).execute();
			for (Row member : group_members) {
				Talker* reciver = &account_client_map[member[0].get<string>()]->talker;
				if (reciver) {
					reciver->send(std::format("+b{};{};{};{}\n", in_sender, row[0].get<string>(), std::to_string(timestamp), content).c_str());
				}
				else {
					
				}
			}
		}
	}
	return 0;
}