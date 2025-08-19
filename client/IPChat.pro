QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++20

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SRC_DIR = "./src"

PRECOMPILED_HEADER = $$SRC_DIR/pch.h

win32 {
    FFMPEG_DIR = "F:/libs/ffmpeg"
    SDL_DIR = "F:/libs/sdl"
    LIBS += -ldwmapi -lUser32
}
INCLUDEPATH += $$FFMPEG_DIR/include \
$$SDL_DIR/include


LIBS += -lavcodec \
-lavformat \
-lavdevice \
-lavutil \
-lswscale \
-lswresample \
-lSDL3

LIBS += -L$$FFMPEG_DIR/lib \
-L$$SDL_DIR/lib


SOURCES += \
    $$SRC_DIR/chataddwindow.cpp \
    $$SRC_DIR/chatlistview.cpp \
    $$SRC_DIR/chatplaintextedit.cpp \
    $$SRC_DIR/chatsession.cpp \
    $$SRC_DIR/englishlineedit.cpp \
    $$SRC_DIR/func.cpp \
    $$SRC_DIR/gear.cpp \
    $$SRC_DIR/loginwindow.cpp \
    $$SRC_DIR/main.cpp \
    $$SRC_DIR/mainwindow.cpp \
    $$SRC_DIR/message.cpp \
    $$SRC_DIR/user.cpp \
    $$SRC_DIR/videochatwindow.cpp

HEADERS += \
    $$SRC_DIR/VideoInfo.h \
    $$SRC_DIR/chataddwindow.h \
    $$SRC_DIR/chatlistview.h \
    $$SRC_DIR/chatplaintextedit.h \
    $$SRC_DIR/chatsession.h \
    $$SRC_DIR/englishlineedit.h \
    $$SRC_DIR/func.h \
    $$SRC_DIR/gear.h \
    $$SRC_DIR/loginwindow.h \
    $$SRC_DIR/mainwindow.h \
    $$SRC_DIR/message.h \
    $$SRC_DIR/pch.h \
    $$SRC_DIR/threadpool.h \
    $$SRC_DIR/user.h \
    $$SRC_DIR/videochatwindow.h

FORMS += \
    $$SRC_DIR/chataddwindow.ui \
    $$SRC_DIR/loginwindow.ui \
    $$SRC_DIR/mainwindow.ui \
    $$SRC_DIR/videochatwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    $$SRC_DIR/res.qrc
