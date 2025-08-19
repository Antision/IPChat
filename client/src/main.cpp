#include "chatsession.h"
#include "loginwindow.h"
#include "mainwindow.h"
#include "threadpool.h"
#include <QApplication>
#include "pch.h"
#include "func.h"
#include "videochatwindow.h"
ants::ThreadPool thread_pool;
ChatSession serverSocket;

#undef main
int main(int argc, char *argv[]) {
    avdevice_register_all();
    QApplication app(argc, argv);
    // ChatObj cb{false,"1111","2222"};
    // VideoChatWindow vw(&cb,nullptr);
    // vw.show();
    LoginWindow w;
    SetDarkModeForWindow(reinterpret_cast<HWND>(w.winId()),true);
    w.show();
    return app.exec();
}
