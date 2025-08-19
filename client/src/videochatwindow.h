#ifndef VIDEOCHATWINDOW_H
#define VIDEOCHATWINDOW_H

#include "pch.h"
#include "user.h"
#include "chatsession.h"
#include "videoinfo.h"
namespace Ui {
class videoChatWindow;
}



class VideoChatWindow : public QWidget
{
    Q_OBJECT

public:
    VideoChatWindow(ChatObj* in_chater, ChatSession *session);
    ChatSession*session;
    void start();
    void videoSendingThreadFunc();
    void videoRecivingThreadFunc();
    void pause();
    void stop();
    std::unique_ptr<std::promise<VideoInfo>> acquireVideoInfoPromise(){
        std::unique_ptr<std::promise<VideoInfo>> videoInfo_pms {new std::promise<VideoInfo>};
        videoInfo = videoInfo_pms->get_future();
        return videoInfo_pms;//编译器会自动做移动,无需std::move
    };
    ~VideoChatWindow();
    WId videoWidgetWid;
    User* chater;
    quint32 ip;
    quint16 port;
    std::future<VideoInfo> videoInfo;//获取对方视频流的属性
    bool work_flag=false;//设为false,则视频推送线程检测到后会停止运行
private:
    Ui::videoChatWindow *ui;
signals:
    void exceptionHappend(QString str);
public slots:
    void showException(QString str);
private slots:
    void on_startButton_clicked();

};

#endif // VIDEOCHATWINDOW_H
