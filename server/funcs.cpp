#include "pch.h"
#include "sqlfuncs.h"
using namespace std;
bool initDatabase() {
	try {
		cout << "Connecting to MySQL server..." << endl;
		dbConn = new Session("mysqlx://root:Network5@127.0.0.1:33060");
		cout << "Connection successful!" << endl;
		ipchat = new Schema(dbConn->getSchema("ipchat"));
		users = new Table(ipchat->getTable("users"));
		friendships = new Table(ipchat->getTable("friendships"));
		group_member = new Table(ipchat->getTable("group_member"));
		groups = new Table(ipchat->getTable("groups"));
		chat_messages = new Table(ipchat->getTable("messages"));
		dbConn->sql("use ipchat").execute();
	}
	catch (const mysqlx::Error& err) {
		cerr << "MySQL Error: " << err.what() << endl;
		return 1;
	}
	catch (const exception& ex) {
		cerr << "General Error: " << ex.what() << endl;
		return 2;
	}
}

std::map<string, Client*> account_client_map;
std::map<Client*, Client*> calling_client_map;

//对于每一个客户端,都在一个线程中执行此函数来处理该客户端
void clientHandle(SOCKET clientSock, int ip, short port) {
	//char buffer[1024];
	Client client(clientSock, ip, port);
	string account;
	vector<string> clientMessages;
	while (true)
	{
		try {
			clientMessages = client.get();
			if (clientMessages.empty()) {
				cout << "客户端断开连接\n";
				account_client_map.erase(account);
				calling_client_map.erase(&client);
				return;
			}
			for (string& str : clientMessages)
			{
				if(str[0] == '-')
				{
					if (str[1] == 'L')
					{
						// 登录请求
						string account_password = str.substr(2);
						// 提取账号
						account = account_password.substr(0, account_password.find(';'));
						// 提取密码
						string password = account_password.substr(account_password.find(';') + 1);
						cout << "user trying to login:" << account << ' ' << password << endl;
						// 检测账号是否存在和密码是否正确
						int ret = login(account, password);
#ifdef _DEBUG
						if (ret == -2 && password == "1")
							ret = 0;
#endif
						if (ret == -1) {
							client.send("-*Laccount not exist\n");
							continue;
						}
						else if (ret == -2) {
							client.send("-*Lpassword error\n");
							continue;
						}
						else {
							account_client_map[account] = &client;
							parseFriends(client.talker, account);
							parseGroups(client.talker, account);
							parseMessages(client.talker, account);
							client.send("++\n");// 执行成功
						}
					}
					else if (str[1] == 'R') {
						// 注册请求
						string account_password = str.substr(2);
						// 提取账号
						account = account_password.substr(0, account_password.find(';'));
						// 提取密码
						string password = account_password.substr(account_password.find(';') + 1);
						// 查询账号是否存在
						RowResult res = users->select("COUNT(*)")
							.where("account = :acc")
							.bind("acc", account)
							.execute();
						// 获取查询结果
						if (Row row = res.fetchOne()) {
							int64_t count = row[0];
							if (count == 0) {
								// 执行注册（插入新用户）
								regist(account, password);
								client.send("++\n");
							}
							else {
								client.send("-*Rduplicate account\n");
							}
						}
					}
					else if (str[1] == 'M' || str[1] == 'B') {
						// 发送信息请求
						string requestContent = str.substr(2);
						//提取账号
						auto parsedContent = split(requestContent, ";");
						enum { sender, reciver, content };
						//std::string query = std::format(R"(insert into messages (sender_account, receiver_id, content,is_group) values ('{}','{}','{}',{}))", parsedContent[sender], parsedContent[reciver], parsedContent[content], (buffer[1] == 'B'));
						//dbConn->sql(query).execute();
						chat_messages->insert("sender_account", "receiver_id", "content", "is_group").values(parsedContent[sender], parsedContent[reciver], parsedContent[content], (str[1] == 'B')).execute();
						client.send("++\n");
						sendMessage(account, parsedContent[reciver], parsedContent[content], (str[1] == 'B'));
					}
					else if (str[1] == 'F' || str[1] == 'G') {
						// 处理好友或群组请求
						string requestContent = str.substr(2);
						auto parsedContent = split(requestContent, ";");
						enum { user_account, target_id };
						if (str[1] == 'F') {
							// 添加好友请求
							friendships->insert("user_account", "friend_account").values(account, parsedContent[target_id]).execute();
							client.send("++\n");
						}
						else if (str[1] == 'G') {
							if (groups->select("id").where("id = :gid").bind("gid", parsedContent[target_id]).execute().count() == 0) {
								// 如果群组不存在，则创建新群组
								groups->insert("id").values(parsedContent[target_id]).execute();
							}
							// 添加群组成员请求
							group_member->insert("member_account", "group_id").values(account, parsedContent[target_id]).execute();
							client.send("++\n");
							parseGroups(client.talker, account); // 
							parseGroupMessages(client.talker, parsedContent[target_id]);
						}
					}
					else if (str[1] == 'D' || str[1] == 'E') {
						// 处理删除好友或退出群组请求
						string requestContent = str.substr(2);
						auto parsedContent = split(requestContent, ";");
						enum { user_account, target_id };
						if (str[1] == 'D') {
							// 删除好友请求
							friendships->remove().where("user_account= :ua and friend_account = :fa").bind("ua", account).bind("fa", parsedContent[target_id]).execute();
							client.send("++\n");
						}
						else if (str[1] == 'E') {
							// 退出群组请求
							group_member->remove().where("group_id = :fa and member_account = :ua").bind("ua", account).bind("fa", parsedContent[target_id]).execute();
							client.send("++\n");
						}
					}
					else if (str[0] == '-') {
						Client* reciver = calling_client_map[&client];
						if (!reciver)
							throw std::runtime_error("reciver is not called by me");
						calling_client_map.erase(&client);
						reciver->send((string("-*c") + account + "\n").c_str());
					}
					else {
						client.send("-**Unknown command\n");
					}
				}
				else if (str[0] == '+') {
					if (str[1] == 'C')
					{
						string requestContent = str.substr(2);
						//提取账号
						auto parsedContent = split(requestContent, ";");
						enum { sender_enum, udpPort_enum, reciver_enum };
						string reciver = parsedContent[reciver_enum];
						client.udpPort = std::stoi(parsedContent[udpPort_enum]);
						try {
							auto it = account_client_map.find(reciver);
							if (it == account_client_map.end())
								throw std::runtime_error("User is offline");
							Client* reciver_client = it->second;

							//如果发送方也在呼叫自己,则开始创建视频通话连接
							if (calling_client_map[reciver_client] == &client) {
								//先向发送方发一个回信,让它准备视频连接
								reciver_client->send(std::format("+c{};{};{}\n", parsedContent[sender_enum], ip, client.udpPort).c_str());
								////
							}
							else {//否则向接收方发送呼叫请求
								// 前面已经确定接收方在线,直接发送
								calling_client_map[&client] = reciver_client;
								reciver_client->send(std::format("+c{};{};{}\n", parsedContent[sender_enum], ip, client.udpPort).c_str());
							}
						}
						catch (std::runtime_error e)
						{
							//否则发回失败消息
							client.send(std::format("-*cUser '{}' is offline\n", reciver).c_str());
						}
					}
					else if (str[1] == 'V') {
						//发送视频数据的信息
						auto parsedContent = split(str.substr(2), ";");
						enum { 
							sender_enum, 
							reciver_enum, 
							width_enum, 
							height_enum, 
							pixelFormat_enum, 
							frameRate_num_enum, 
							frameRate_den_enum
						};
						try {
							auto it = account_client_map.find(parsedContent[reciver_enum]);
							if (it == account_client_map.end())
								throw std::runtime_error("User is offline");
							Client* reciver_client = it->second;
							reciver_client->send(std::format("+v{};{};{};{};{};{}\n", 
								parsedContent[sender_enum], parsedContent[width_enum],
								parsedContent[height_enum], parsedContent[pixelFormat_enum],
								parsedContent[frameRate_num_enum], parsedContent[frameRate_den_enum]).c_str());
						}
						catch (std::runtime_error e)
						{
							//否则发回失败消息
							client.send(std::format("-*cUser '{}' is offline\n", parsedContent[reciver_enum]).c_str());
						}
					}
				}
			}
		}
		catch (const mysqlx::Error& err) {
			// 处理数据库错误
			std::cerr << "SQL Error: " << err.what() << std::endl;
			client.send("-**SQL Error\n");
		}
		catch (const std::exception& ex) {
			// 处理其他异常
			std::cerr << "Error: " << ex.what() << std::endl;
			client.send("-**System Error\n");
		}
	}
	return;
}
