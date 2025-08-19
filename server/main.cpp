#include "pch.h"
#include "sqlfuncs.h"
#include "Talker.h"
using namespace std;
#pragma comment(lib,"ws2_32.lib") //加载套接字库
#pragma comment(lib, "/vs14/mysqlcppconnx.lib")//sql库
ants::ThreadPool threadpool;

extern map<string, pair<int, int>> account_client_map;

std::map < std::pair<int, int>, std::string, decltype([](const std::pair<int, int>& a, const std::pair<int, int>& b) -> bool {
	if (a.first < b.first)
		return true;
	if (a.first == b.first)
		return a.second < b.second;
	return false;
	}) > ip_id_map;//{ip,port} id

void clientHandle(SOCKET clientSock, int ip, short port);
bool initDatabase();

int main() {
	initDatabase();
	//windows使用socket需要先加载套接字库
	WSADATA wsaData;
	int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
	//WSAStartup 参数1:版本号  参数2(传出参数):
	if (result != 0) {
		std::cerr << "WSAStartup failed with error: " << result << std::endl;
		return 1;
	}

	SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

	if (sock == INVALID_SOCKET) {
		std::cerr << "Socket creation failed with error: " << WSAGetLastError() << std::endl;
		WSACleanup();
		return 1;
	}

	sockaddr_in serverAddr;
	serverAddr.sin_family = AF_INET;
	serverAddr.sin_port = htons(36036);
	serverAddr.sin_addr.s_addr = INADDR_ANY; //INADDR_ANY表示接受任意IP地址的连接

	//防止C++将bind识别为std里的bind,bind前面加::
	if (::bind(sock, (SOCKADDR*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
		cerr << "bind failed with error: " << WSAGetLastError() << endl;
		return -1;
	}

	listen(sock, SOMAXCONN);

	sockaddr_in clientAddr;
	int clientAddr_size = sizeof(sockaddr_in);

	//循环接受新客户端的连接,每发来一个连接都添加一个新线程池任务,用于向接收方服务器回信
	while (true) {
		SOCKET clientSock = accept(sock, (sockaddr*)(&clientAddr), &clientAddr_size);
		{
			char ipbuffer[32];
			int ip = clientAddr.sin_addr.s_addr;
			cout << "recived connection. ip:" << inet_ntop(AF_INET, &clientAddr.sin_addr.s_addr, ipbuffer, sizeof(ipbuffer));
			cout << " port:" << ntohs(clientAddr.sin_port);
		}
		threadpool.add(clientHandle, clientSock, ntohl(clientAddr.sin_addr.s_addr), ntohs(clientAddr.sin_port));
	}
	closesocket(sock);
	return 0;
}