#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chataddwindow.h"
#include "chatplaintextedit.h"
#include "pch.h"
#include "videochatwindow.h"
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    //好友框
    chatobjModel = new ChatObjModel;
    ui->chaterListView->setModel(chatobjModel);

    StringItemDelegate *delegate = new StringItemDelegate(ui->chaterListView);
    ui->chaterListView->setItemDelegate(delegate);

    ui->chaterListView->setDragEnabled(true);
    ui->chaterListView->setAcceptDrops(true);
    ui->chaterListView->setDropIndicatorShown(true);
    ui->chaterListView->setDragDropMode(QAbstractItemView::InternalMove);

    // 2. 禁用覆盖模式，改成「插入移动」
    // ui->chaterListView->setDragDropOverwriteMode(false);

    ui->chaterListView->setSelectionMode(QAbstractItemView::SelectionMode::ExtendedSelection); //多选
    ui->chaterListView->setDropIndicatorShown(true); //拖拽时显示指示器

    // （可选）明确指定是 MoveAction
    ui->chaterListView->setDefaultDropAction(Qt::MoveAction);


    //消息框
    msgModel = new MessageModel;
    ui->messageListView->setModel(msgModel);
    messageDelegate = new MessageItemDelegate;
    ui->messageListView->setItemDelegate(messageDelegate);

    //点击好友,消息框锁定到该角色
    connect(ui->chaterListView->selectionModel(),&QItemSelectionModel::selectionChanged,this,&MainWindow::on_select,Qt::DirectConnection);

    connect((ChatListView*)ui->chaterListView,&ChatListView::objDeleted,this,[this](ChatObj*obj){
        if(!obj->is_group)
            session->friends.erase(obj->id);
        else
            session->groups.erase(obj->id);
        session->send(QString("%1%2;%3\n").arg(obj->is_group?"-E":"-D").arg(session->me->id).arg(obj->id));
        delete obj;
    });

    //输入框
    connect(ui->plainTextEdit,&ChatPlainTextEdit::onEnterClicked,this,&MainWindow::on_sendButton_clicked,Qt::DirectConnection);
    //输入框工具栏
    QHBoxLayout* toolBarLayout = new QHBoxLayout;
    ui->toolBar->setLayout(toolBarLayout);
    toolBarLayout->setSpacing(0);
    toolBarLayout->setContentsMargins(0,0,0,0);
    toolBarLayout->addSpacing(1);
    videoChatButton = new QPushButton;//视频通话按钮
    videoChatButton->setMaximumWidth(50);
    videoChatButton->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Expanding);
    // videoChatButton->setFlat(true);
    videoChatButton->setIcon(QIcon(":/../res/chat_videochat.png"));
    videoChatButton->setIconSize(QSize(20, 20)); // 设置按钮图标大小
    videoChatButton->setStyleSheet(R"(
QPushButton {
    background-color: rgba(0,0,0,0);
    border: none;
}
QPushButton:hover:!pressed {
    background-color: rgba(91,217,255,100);
}
QPushButton:pressed {
    background-color: rgba(91,217,255,150);
}
)");
    connect(videoChatButton,&QPushButton::clicked,this,&MainWindow::on_videoChatButton_clicked);

    toolBarLayout->addWidget(videoChatButton);
    toolBarLayout->addSpacerItem(new QSpacerItem{0,0,QSizePolicy::Expanding,QSizePolicy::Fixed});

    // 创建提示效果标签
    hintLabel = new QLabel(ui->chaterListView->viewport());
    hintLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    hintLabel->setAlignment(Qt::AlignCenter);
    hintLabel->setStyleSheet(
        "background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(255, 50, 50, 200),"
        "  stop:0.3 rgba(255, 50, 50, 50),"
        "  stop:1 transparent);"
        "color: white;"
        "font-weight: bold;"
        "font-size: 14pt;"
        );
    hintLabel->setText("↑ Scroll to Target ↑");
    hintLabel->resize(ui->chaterListView->viewport()->width(), 60);
    hintLabel->move(0, -hintLabel->height());
    hintLabel->hide();

    //创建消息提示按钮
    notifyButton = new QPushButton(this);
    notifyButton->setStyleSheet(R"(
*{
font-family: Segoe UI;
font-size: 12pt;
color: white;
background-color:rgba(155,155,155,200);
border:1px solid red;
}

*:hover{
color:rgb(20,20,20);
border:1px solid white;
}
)");
    notifyButton->setText("calling you");
    notifyButton->hide();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_addChat_button_clicked()
{
    ChatAddWindow* chataddwindow = new ChatAddWindow;
    chataddwindow->session=session;

    connect(chataddwindow,&ChatAddWindow::addChatObj,this,&MainWindow::addChatObj,Qt::DirectConnection);
    chataddwindow->show();
}


void MainWindow::on_sendButton_clicked()
{
    QString content = ui->plainTextEdit->toPlainText();
    ui->plainTextEdit->clear();
    ChatObj* obj = qvariant_cast<ChatObj*>(ui->chaterListView->selectionModel()->currentIndex().data());
    if(!obj)//用于处理好友被删除后再发送消息的情况
        return;
    session->send((obj->is_group?QString("-B"):QString("-M")) + session->me->id + ';' + obj->id + ';'+ content+"\n");
    Message* newmsg = new Message{session->me->id,obj->id,content,(int)QDateTime::currentSecsSinceEpoch(),obj->is_group,0};
    session->messages.insert(newmsg);
    msgModel->append(newmsg);
}

void MainWindow::on_videoChatButton_clicked(){
    ChatObj* obj = qvariant_cast<ChatObj*>(ui->chaterListView->selectionModel()->currentIndex().data());
    if(!obj||obj->is_group)//群聊暂不支持视频聊天
        return;
    on_videoChatSend();
}

void MainWindow::addChatObj(QString id, bool is_group){
    if(is_group){
        Group* newgroup = new Group{is_group,id,""};
        session->groups[id]=newgroup;
        chatobjModel->append(newgroup);
    }else {
        User* user = new User{is_group,id,""};
        chatobjModel->append(user);
        session->friends[id] = user;
    }
}

void MainWindow::on_select(const QItemSelection &selected, const QItemSelection &deselected)
{
    if(!selected.empty()){
        ChatObj* obj = qvariant_cast<ChatObj*>(selected.front().indexes().front().data());
        msgModel->getMessages(session->me,obj,&session->messages);
        ui->id_label->setText(obj->id);
    }
}

//用于实现视频通话/新消息的红色发光效果
class HighlightEffect : public QGraphicsEffect
{
public:
    HighlightEffect(QObject *parent = nullptr) : QGraphicsEffect(parent) {}

protected:
    void draw(QPainter *painter) override {
        QPoint offset;
        QPixmap pixmap = sourcePixmap(Qt::DeviceCoordinates, &offset);
        painter->drawPixmap(offset, pixmap);

        // 绘制红色渐变遮罩
        QLinearGradient gradient(0, 0, 0, pixmap.height());
        gradient.setColorAt(0, QColor(255, 0, 0, 100));
        gradient.setColorAt(0.3, Qt::transparent);
        painter->fillRect(QRect(offset, pixmap.size()), gradient);
    }
};

void MainWindow::on_videoChatRecived(QString sender_id, quint32 ip, quint16 port){
    bool current=false;
    int index = 0;
    QListView * chaterListView = ui->chaterListView;
    ChatObjModel* chaterListModel = static_cast<ChatObjModel*>(chaterListView->model());
    auto sender_iter = session->friends.find(sender_id);
    if(sender_iter==session->friends.end()){
        throw std::runtime_error("Recived a video call from a non-friend user");
    }
    User*sender = sender_iter->second;

    if(sender == session->currentVideoChater){
        //如果sender就是自己刚才发送视频通话请求的对象,则立刻开始发视频数据包
        startVideoChat(sender,ip,port);//给startVideoChat传入聊天对象,ip,端口,准备开始视频通话
    }else{
        session->Caller.insert({sender,{ip,port}});//将打来电话的人加入Caller中,如果一会同意了电话,则直接开始发视频包,不需要等待回应
        ChatObj* currentChater = qvariant_cast<ChatObj*>(chaterListView->selectionModel()->currentIndex().data());
        if(currentChater && sender==currentChater){
            //如果这个视频通话就是正在聊天的人打过来的.设current为true
            current=true;
        }else{
            //如果不是,则显示notifyLabel在合适位置
            int size = chaterListModel->chatObjs.size();
            bool found=false;
            for(;index<size;++index){
                if(chaterListModel->chatObjs[index]==sender){
                    found=true;
                    notifyIndex = chaterListView->model()->index(index,0);//找到索引后,赋值给成员变量notifyIndex                   
                    break;
                }
            }
            //如果没找到该人,抛出异常
            if(!found)
                throw(std::exception("recived a call from an unknown user"));
            updateButtonPosition();
        }
        notifyButton->disconnect();
        notifyButton->raise();
        //notifyButton被点击后消失,并尝试滚动至打电话的那个人
        connect(notifyButton,&QPushButton::clicked,this,[this](){
            //尝试滚动至该人
            ui->chaterListView->scrollTo(notifyIndex, QAbstractItemView::PositionAtCenter);
            notifyButton->hide();
            notifyButton->disconnect();
        },Qt::DirectConnection);

        //在滑动聊天对象表时,更新notifyButton的位置
        connect(chaterListView->verticalScrollBar(),&QScrollBar::valueChanged,this,&MainWindow::updateButtonPosition);
        //如果不点击notifyButton,它也会在5秒后自行消失,我们将负责销毁notifyButton的QTimer的父对象设为了notifyButton,确保notifyButton不会被重复销毁
        QTimer* autoHideNotifyButton = new QTimer{notifyButton};
        connect(autoHideNotifyButton,&QTimer::timeout,autoHideNotifyButton,[this,autoHideNotifyButton](){
            notifyButton->hide();
            notifyButton->disconnect();
            autoHideNotifyButton->deleteLater();
        });
        autoHideNotifyButton->setSingleShot(true);
        autoHideNotifyButton->start(15000);
        notifyButton->show();
        //如果这个视频通话就是正在聊天的人打过来的,就让notifyLabel显示在视频通话按钮上方
        if(current)
            notifyButton->move(videoChatButton->x()+(videoChatButton->width()-notifyButton->width())/2,videoChatButton->y()-notifyButton->height()-1);
        else {
            //否则,连接updateButtonPosition函数
            connect(chaterListView->verticalScrollBar(), &QScrollBar::valueChanged,
                    notifyButton,[this](){updateButtonPosition();});
        }
    }

}
void MainWindow::on_videoChatSend(){
    //将currentVideoChater设为当前的聊天对象,因为是在和该对象聊天时点击的按钮
    ChatObj*currentChater = qvariant_cast<ChatObj*>(ui->chaterListView->selectionModel()->currentIndex().data());
    session->currentVideoChater = currentChater;//给session设置上去currentChater
    session->prepareUdpConnection();//准备udp连接,把端口给对面发过去
    session->send(QString("+C%1;%2;%3\n").arg(session->me->id).arg(session->udpSocket.localPort()).arg(currentChater->id));
    if(auto it = session->Caller.find(currentChater);it!=session->Caller.end()){
        //如果这个人已经给自己打来了,那我们实际上就是同意了对方的视频聊天申请,直接开始准备视频通话
        startVideoChat(currentChater,it->second.first,it->second.second);//给startVideoChat传入聊天对象,ip,端口,准备开始视频通话
    }
}

void MainWindow::updateButtonPosition() {
    if (!notifyIndex.isValid()) return;
    QListView * chaterListView = ui->chaterListView;
    // 获取项在视口中的位置
    QRect itemRect = chaterListView->visualRect(notifyIndex);

    // 如果项在可视区域内
    if (!itemRect.isNull() && itemRect.top() >= 0 &&
        itemRect.bottom() <= chaterListView->viewport()->height()) {

        // 计算按钮位置（列表右侧居中）
        int buttonX = chaterListView->geometry().right() + 10;
        int buttonY = chaterListView->mapTo(this, QPoint(0, itemRect.center().y())).y()
                      - notifyButton->height()/2;

        notifyButton->move(buttonX, buttonY);
        notifyButton->show();
        notifyButton->raise();
        hintLabel->hide();
    }
    // 如果项在可视区域外
    else {
        // 在列表顶部显示按钮
        int buttonX = chaterListView->geometry().left() +
                      (chaterListView->width() - notifyButton->width()) / 2;
        int buttonY = chaterListView->geometry().top();
        notifyButton->move(buttonX, buttonY);
        notifyButton->show();
        notifyButton->raise();

        // 显示提示效果
        hintLabel->show();
        hintLabel->raise();

        // 动画效果
        QPropertyAnimation *anim = new QPropertyAnimation(hintLabel, "pos", this);
        anim->setDuration(300);
        anim->setStartValue(QPoint(0, -hintLabel->height()));
        anim->setEndValue(QPoint(0, 0));
        anim->setEasingCurve(QEasingCurve::OutQuad);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void MainWindow::startVideoChat(ChatObj *chater, quint32 ip, quint16 port){
    if(videoChatWindow)
        videoChatWindow->deleteLater();
    session->holePunch();
    session->CallerIp = ip;
    session->CallerPort = port;
    videoChatWindow = new VideoChatWindow(chater,session);
    videoChatWindow->show();
    session->CallerVideoInfo = videoChatWindow->acquireVideoInfoPromise();
    return;
}
void MainWindow::reciveDataFromClient(QVector<QString> buffer){
    // do{
    for(QString str:buffer){
        parseCommand(str);
    }
    buffer = session->get(false);
    for(QString str:buffer){
        parseCommand(str);
    }
    // }while(session->connected);
}

void MainWindow::parseCommand(QString &str){
    if(str.startsWith("+f")){//好友
        QString account = str.mid(2);
        User* newuser = new User{false,account,""};
        session->friends.insert({account,newuser});
        chatobjModel->append(newuser);
    }else if(str.startsWith("+g")){//群组
        QStringList group_account = str.mid(2).split(";");
        Group* theGroup=nullptr;
        if(session->groups.find(group_account[0])==session->groups.end()){
            theGroup=new Group{true,group_account[0],""};
            session->groups[group_account[0]]=theGroup;
            chatobjModel->append(theGroup);
        }else{
            theGroup = session->groups[group_account[0]];
        }
    }else if(int reciver_type = str.startsWith("+b")?2:str.startsWith("+m")?1:0;reciver_type!=0){//消息
        QStringList args = str.mid(2).split(";");
        bool ifgroup = (reciver_type==2); //是否为群聊消息
        Message* newmsg= new Message{args[0],args[1],args[3],args[2].toLongLong(),ifgroup};
        session->messages.insert(newmsg);

        //如果是实时消息,则立刻将其添加到消息窗口中
        if(ui->chaterListView->selectionModel()->currentIndex().isValid()){
            //如果是私聊,判断消息发送者是否为当前的聊天对象,如果是群聊,判断消息接收者是否为当前的群聊
            //注意一个判断发送者,一个判断接收者
            if((!ifgroup&&qvariant_cast<ChatObj*>(ui->chaterListView->selectionModel()->currentIndex().data())->id==args[0])||
                (ifgroup&&qvariant_cast<ChatObj*>(ui->chaterListView->selectionModel()->currentIndex().data())->id==args[1])
                ){
                msgModel->append(newmsg);
                ui->messageListView->scrollToBottom();
            }
        }
    }else if(str.startsWith("+c")){
        QStringList args= str.mid(2).split(';');
        enum{chater,ip,port};
        on_videoChatRecived(args[chater],std::stoi(args[ip].toStdString()),std::stoi(args[port].toStdString()));//将视频发起者传到MainWindow的另一个成员函数中,由它在MainWindow中显示视频通话的提示
    }else if(str.startsWith("-*c")){
        //-*c表示拒绝/切断/撤销视频通话
        QString account= str.mid(3);
        if(session->currentVideoChater&&session->currentVideoChater->id==account){
            session->currentVideoChater=nullptr;
        }else{
            for(auto it = session->Caller.begin();;){
                if((*it).first->id ==account){
                    it=session->Caller.erase(it);
                }else
                    ++it;
            }
        }
    }else if(str.startsWith("+v")&&session->CallerVideoInfo){
        QStringList infoStrList = str.mid(2).split(";");
        enum {
            sender_enum,
            width_enum,
            length_enum,
            pixelFormat_enum,
            frameRate_num_enum,
            frameRate_den_enum
        };
        if(session->currentVideoChater&&infoStrList[sender_enum]==session->currentVideoChater->id){
            session->CallerVideoInfo->set_value(
                {
                    infoStrList[width_enum].toInt(),
                    infoStrList[length_enum].toInt(),
                    (AVPixelFormat)infoStrList[pixelFormat_enum].toInt(),
                    {infoStrList[frameRate_num_enum].toInt(),infoStrList[frameRate_den_enum].toInt()}
                });
        }
    }
}


