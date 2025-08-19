#ifndef CHATSESSION_H
#define CHATSESSION_H
#include "message.h"
#include "pch.h"
#include "user.h"
#include "videoinfo.h"

class ChatSession:public QObject{
    Q_OBJECT
public:
    bool connected=false;
    QTcpSocket socket;//tcp套接字,用来连接服务器
    ChatSession(){
        connect(&socket, &QTcpSocket::disconnected, this, &ChatSession::onDisconnect, Qt::DirectConnection);
    }
    bool connectServer(QString ip, quint16 port){
        if(connected&&ip==socket.peerAddress().toString())
            return true;
        socket.abort();
        socket.connectToHost(ip, port);
        if (!socket.waitForConnected(5000)) {
            qDebug() << "Connection timed out";
            connected=false;
        }else{
            connected=true;
        }
        return connected;
    }
    bool is_closed = false;
    int recvnum = 0;//记录上次调用get接收消息时收到的字符数
    QString buffer_remaining;//没有被处理的剩余数据缓存
    std::mutex get_mt;
    QVector<QString> get(bool block=false);//获取接收的消息,返回一个字符串数组,每个元素为一行
    std::mutex send_mt;

    User*me;
    std::map<QString,User*>friends;
    std::map<QString,Group*>groups;
    std::set<Message*,decltype([](Message* a,Message* b){
             if(a->sender!=b->sender){
                 return a->sender<b->sender;
             }else if(a->reciver!=b->reciver){
                 return a->reciver<b->reciver;
             }else if(a->is_group!=b->is_group){
                 return a->is_group<b->is_group;
             }
             else
return a->timestamp<b->timestamp; })>messages;

    ChatObj*currentVideoChater=nullptr;//正在视频聊天的对象
    QUdpSocket udpSocket;//udp Socket,用来和另一个客户端视频通话
    Gear gear;//用于发送和读取udp切片消息的结构
    char udpRecvBuffer[65536];
    // void gearRecvFunc(){//开始通过udpSocket接收对方的视频包,并将数据存入到gear中.该函数应该被放入到一个线程中执行
    //     QHostAddress callerip{CallerIp};
    //     while(udpSocket.waitForReadyRead(180000)){
    //         quint64 dataSize = udpSocket.readDatagram(udpRecvBuffer,65536,&callerip,&CallerPort);
    //         if(dataSize<6||dataSize>65534)
    //             continue;
    //         // 健壮的协议解析
    //         char* end_ptr = nullptr;
    //         char* start = (char*)udpRecvBuffer;

    //         unsigned long packetIndex = strtoul(start, &end_ptr, 10);
    //         if (!end_ptr || *end_ptr != '\0') continue;

    //         start = end_ptr + 1;
    //         unsigned long sliceIndex = strtoul(start, &end_ptr, 10);
    //         if (!end_ptr || *end_ptr != '\0') continue;

    //         start = end_ptr + 1;
    //         unsigned long sliceCount = strtoul(start, &end_ptr, 10);
    //         if (!end_ptr || *end_ptr != '\0') continue;

    //         uint8_t* data = (uint8_t*)(end_ptr + 1);
    //         size_t data_size = dataSize - (data - (uint8_t*)udpRecvBuffer);

    //         gear.insertSlice(packetIndex, sliceCount, sliceIndex, data, data_size, true);
    //     }
    // }
    quint16 prepareUdpConnection(){//让UdpSocket绑定端口
        quint16 port = udpSocket.localPort();
        if(port==0){
            udpSocket.bind(QHostAddress::Any, 0);
            return udpSocket.localPort();
        }
        else
            return port;
    }

    void holePunch(){
        holePunchTimer.setInterval(3000);
        connect(&holePunchTimer,&QTimer::timeout,&holePunchTimer,[this](){
            udpSend("",0);
        },Qt::DirectConnection);
        connect(&udpSocket,&QUdpSocket::readyRead,this,[this](){
            holeReady=true;
            udpSocket.readDatagram(0,0);
        },Qt::SingleShotConnection);
        holePunchTimer.start();
    }

    std::map<ChatObj*,std::pair<quint32,quint16>>Caller;//发来视频聊天请求的对象 {聊天对象,{ip地址,端口}}
    std::unique_ptr<std::promise<VideoInfo>> CallerVideoInfo;//视频聊天对象的视频信息
    quint32 CallerIp;//发来视频聊天请求的ip
    quint16 CallerPort;//发来视频聊天请求的端口
    bool holeReady=false;//打洞是否成功  当打洞时收到对方的数据包时,将该值设为true,但打洞不会停止,直到视频聊天正式开始
    QTimer holePunchTimer;//打洞定时器
public slots:
    void onDisconnect(){
        connected=false;
    }
    void stopHolePunch(){
        holePunchTimer.stop();
        holePunchTimer.disconnect();
    }
    int send(const QString&data) {
        // 转换为字节数组
        qint64 bytesWritten = socket.write(data.toUtf8());
        return 0;
    }
    qint64 udpSend(const char* content,size_t len){
        return udpSocket.writeDatagram(content,len,QHostAddress(CallerIp),CallerPort);
    }
    // decltype(std::bind(&ChatSession::udpSend,(ChatSession*)nullptr,std::placeholders::_1,std::placeholders::_2)) sendfunc= std::bind(&ChatSession::udpSend,this,std::placeholders::_1,std::placeholders::_2);
    void udpSendAVPacket(AVPacket*pkt,int index){
        static auto sendfunc = std::bind(&ChatSession::udpSend,this,std::placeholders::_1,std::placeholders::_2);
        gear.sliceAndSend(index,pkt->data,pkt->size,1536,sendfunc);
        // udpSend((const char*)pkt->data,pkt->size);
        av_packet_unref(pkt);
        av_packet_free(&pkt);
    }
private:

};
extern ChatSession serverSocket;
#endif // CHATSESSION_H
