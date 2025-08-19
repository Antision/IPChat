#pragma once
#include "pch.h"

std::vector<std::string> split(const std::string& str, const std::string& delimiter);

//抽象客户端,可向其发送信息和接收信息
class Talker
{
public:
	Talker(SOCKET& in_TargetSocket):TargetSocket(in_TargetSocket){}
	SOCKET TargetSocket;
	bool is_closed = false;
	std::vector<std::string> get();//获取接收的消息,返回一个字符串数组,每个元素为一行
	int send(const char*data) const {
		return ::send(TargetSocket, data, strlen(data), 0);
	}
private:
	char buffer[1024];
	int recvnum = 0;//记录上次调用get接收消息时收到的字符数
	std::string buffer_remaining;//没有被处理的剩余数据缓存
};

class Client {
public:
	Client(SOCKET& in_TargetSocket, uint32_t ip, uint16_t port) :talker(in_TargetSocket), ip(ip), port(port) {
	
	}
	Talker talker;
	uint32_t ip;
	uint16_t port;
	uint16_t udpPort;
	int send(const char* data) const {
		return talker.send(data);
	}
	std::vector<std::string> get() {
		return talker.get();
	}
};