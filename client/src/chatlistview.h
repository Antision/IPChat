#ifndef CHATLISTVIEW_H
#define CHATLISTVIEW_H
#include "pch.h"
#include "user.h"
#include "chatsession.h"


class StringItemDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        // 获取聊天对象数据
        ChatObj* chat = qvariant_cast<ChatObj*>(index.data(Qt::DisplayRole));
        if (!chat) return;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        // 设置悬停状态
        bool hovered = option.state & QStyle::State_MouseOver;
        bool selected = option.state & QStyle::State_Selected;
        int borderWidth = hovered ? 2 : 1; // 悬停时边框加粗

        // 调整内容区域（考虑边框宽度）
        QRect contentRect = option.rect.adjusted(borderWidth, borderWidth, -borderWidth, -borderWidth);

        // 创建渐变背景
        QLinearGradient gradient(option.rect.topLeft(), option.rect.bottomLeft());
        if(selected){
            // 选中时变亮 (增加亮度值)
            gradient.setColorAt(0.0, QColor(0, 120, 0)); // 浅灰
            gradient.setColorAt(0.3, QColor(0, 30, 0));    // 深灰
            gradient.setColorAt(1.0, QColor(0, 0, 0));    // 深灰
        }
        else if (hovered) {
            // 悬停时变亮 (增加亮度值)
            gradient.setColorAt(0.0, QColor(180, 180, 180)); // 浅灰
            gradient.setColorAt(0.3, QColor(70, 70, 70));    // 深灰
            gradient.setColorAt(1.0, QColor(0, 0, 0));    // 深灰
        } else {
            // 正常状态渐变 (1:5 灰黑比例)
            gradient.setColorAt(0.0, QColor(100, 100, 100)); // 灰色
            gradient.setColorAt(0.3, QColor(40, 40, 40));   // 接近黑色
            gradient.setColorAt(1.0, QColor(0, 0, 0));    // 深灰
        }

        // 绘制背景
        painter->fillRect(option.rect, gradient);

        // 绘制边框
        painter->setPen(QPen(Qt::white, borderWidth));
        painter->drawRect(option.rect.adjusted(0, 0, -1, -1)); // -1 确保边框完全可见

        // 绘制名称文本
        painter->setPen(Qt::white);
        QFont font = painter->font();
        font.setFamily("Segoe UI");
        font.setBold(true);
        painter->setFont(font);

        // 文本边距和省略处理
        QRect textRect = contentRect.adjusted(5, 0, -5, 0);
        QString elidedName = painter->fontMetrics().elidedText(
            chat->id, Qt::ElideRight, textRect.width());

        painter->drawText(textRect, Qt::AlignVCenter, elidedName);

        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        // 设置合适的项目高度
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(40); // 推荐高度
        return size;
    }
};

class ChatObjModel : public QAbstractItemModel{public:
    using QAbstractItemModel::QAbstractItemModel;
    QList<ChatObj*> chatObjs;
    Qt::DropActions supportedDropActions() const override {
        return Qt::MoveAction;
    }
    int columnCount(const QModelIndex&)const override{return 1;}
    int rowCount(const QModelIndex&)const override{
        return chatObjs.size();
    }
    void append(ChatObj*in_obj){
        beginInsertRows(QModelIndex(),chatObjs.size(),chatObjs.size());
        chatObjs.append(in_obj);
        endInsertRows();
    }
    ChatObj* erase(int i){
        beginRemoveRows(QModelIndex{},i,i);
        ChatObj* itemptr = chatObjs.at(i);
        chatObjs.removeAt(i);
        endRemoveRows();
        return itemptr;
    }
    QModelIndex parent(const QModelIndex &index) const override{return QModelIndex{};}
    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override{
        if (!hasIndex(row, column, parent))
            return QModelIndex();
        return createIndex(row,column);
    }
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override{
        return QVariant::fromValue(chatObjs[index.row()]);
    }
    QStringList mimeTypes() const override {
        return {"application/x-qabstractitemmodeldatalist"};
    }
    QMimeData *mimeData(const QModelIndexList &indexes) const override {
        QMimeData *mimeData = new QMimeData();

        // QByteArray rowObjData;
        // QDataStream rowObjData_stream(&rowObjData, QIODevice::WriteOnly);
        // QList<int> objs;

        QByteArray sourceRowsData;
        QDataStream stream(&sourceRowsData, QIODevice::WriteOnly);
        QVector<int> rowList;

        for (const QModelIndex &index : indexes) {
            if (index.isValid()){
                // objs << qvariant_cast<int>(data(index, Qt::DisplayRole));
                rowList.push_back(index.row());
            }
        }
        stream<<rowList;
        // rowObjData_stream<<objs;
        // mimeData->setData("application/x-qabstractitemmodeldatalist", rowObjData);
        mimeData->setData("internalDragRows",sourceRowsData);
        return mimeData;
    }
    Qt::ItemFlags flags(const QModelIndex &index) const override {
        Qt::ItemFlags defaultFlags = QAbstractItemModel::flags(index);
        if (index.isValid())
            return defaultFlags | Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled;
        else
            return defaultFlags | Qt::ItemIsDropEnabled;
    }

    bool dropMimeData(const QMimeData *data, Qt::DropAction action,
                      int row, int column, const QModelIndex &parent) override {
        if (action == Qt::IgnoreAction)
            return true;

        if (!data->hasFormat("application/x-qabstractitemmodeldatalist"))
            return false;

        QStringList newItems = QString::fromUtf8(data->data("application/x-qabstractitemmodeldatalist")).split("\n");

        if(row==-1){
            //当被拖到某个项上方时,row==-1,此时需要通过index来获取被覆盖的行
            row=parent.row()+1;
            if(row==0)//若+1后,row==0,则说明parent.row()==-1,则表示该项被拖到了表格下方的空白区域
                row=chatObjs.size();
        }
        //在data的"internalDragRows"格式中,data()写入了所有被拖动项的索引
        if(data->hasFormat("internalDragRows")){
            QByteArray sourceRowsData=data->data("internalDragRows");
            QDataStream stream(&sourceRowsData, QIODevice::ReadOnly);
            QVector<int>sourceRows;
            stream>>sourceRows;
            moveItems(sourceRows,row);
        }else{
            // beginInsertRows(QModelIndex(), row, row + newItems.size() - 1);
            // for (int i = 0; i < newItems.size(); ++i) {
            //     chatObjs.insert(row + i, newItems[i]);
            // }
            // endInsertRows();
        }
        return true;
    }

    void moveItems(QVector<int>&rowsToMove,int dstRow){
        std::sort(rowsToMove.begin(), rowsToMove.end(), std::greater<int>());
        //处理每一项的移动
        for(int r:rowsToMove){
            //如果该项从上向下拖动,则注意该项被"拿出来"时,对于QList::move来说,目标地址的索引应该-1,因为它看的是最终位置
            //而对于beginMoveRows来说,无论向上还是向下,目标索引都不变,所以下面新添了一个beginDest变量来补偿dstRow的-1
            //对于多项拖动来说,由于是按照先移动大索引再移动小索引的顺序来的,为了保证拖动完后 被拖动项的相对位置不变,要将索引-1以确保上面的项依旧在下面的项的上方
            if(r<dstRow){
                --dstRow;
            }else{
                //如果该项从下向上拖动,则要注意所有dstRow下方的项的索引都+1了,而dstRow上方的不变,为什么是"所有",因为我们移动项目是按照先移动大索引再移动小索引的顺序来的,假如我们没有这么做,则当前拖动项(r)下方的项的索引其实也不会变
                for(int&i:rowsToMove)
                    if(i>dstRow)
                        ++i;
            }
            /*
             beginMoveRows中的目标参数(beginDest)指的是拖拽前目标处的索引位置,
而QList::move的dstRow指的是拖拽后目标的索引位置,因此加了一行三目表达式计算beginDest
用于处理从上向下拖拽时造成的索引变化问题
*/
            int beginDest = (dstRow > r ? dstRow + 1 : dstRow);
            if(r!=beginDest){
                beginMoveRows(QModelIndex(),r,r,QModelIndex(),beginDest);
                chatObjs.move(r,dstRow);
                endMoveRows();
            }

        }
    }
};
class ChatListView:public QListView{
    Q_OBJECT
public:
    ChatListView(QWidget *parent = nullptr) : QListView(parent) {
        // 设置上下文菜单策略
        setContextMenuPolicy(Qt::CustomContextMenu);

        // 连接信号与槽
        connect(this, &QListView::customContextMenuRequested,
                this, &ChatListView::showContextMenu,Qt::DirectConnection);
    }

private slots:
    void showContextMenu(const QPoint &pos) {
        // 创建菜单对象
        QMenu menu(this);
        menu.setStyleSheet("color:white");
        // 添加菜单项
        QAction *actionDelete = menu.addAction("delete");
        actionDelete->setIcon(QIcon(":/../res/menu_remove.png"));
        // 显示菜单并获取用户选择
        QAction *selectedAction = menu.exec(viewport()->mapToGlobal(pos));

        // 处理菜单动作
        if (selectedAction == actionDelete) {
            onDeleteItem();
        }
    }
signals:
    void objDeleted(ChatObj*);
private:
    void onDeleteItem() {
        // 删除选中项
        if (currentIndex().isValid()) {
            ChatObj* deleted_obj = ((ChatObjModel*)model())->erase(currentIndex().row());
            emit objDeleted(deleted_obj);
        }
    }
};

class MessageItemDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    User*me;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        painter->save();

        // 获取消息数据
        auto msg = qvariant_cast<Message*>(index.data(Qt::DisplayRole));
        if (!msg) {
            QStyledItemDelegate::paint(painter, option, index);
            painter->restore();
            return;
        }

        bool isMe = (me->id == msg->sender);
        bool isFailed = (msg->state == -2);

        // 设置背景
        QRect rect = option.rect;
        if (option.state & QStyle::State_MouseOver) {
            painter->fillRect(rect, QColor(10, 10, 10)); // 鼠标悬停时微灰
        } else {
            painter->fillRect(rect, Qt::black); // 默认黑色背景
        }

        // 发送失败的特殊样式
        if (isFailed) {
            QPen redPen(QColor(150, 0, 0));
            redPen.setWidth(2);
            painter->setPen(redPen);
            painter->drawRect(rect.adjusted(1, 1, -1, -1));
        }

        // 设置字体和颜色
        painter->setPen(Qt::white);

        // 设置小字体 (8px)
        QFont smallFont = painter->font();
        smallFont.setPointSize(8);
        smallFont.setFamily("Segoe UI");
        QFontMetrics smallFm(smallFont);

        // 设置大字体 (12px)
        QFont largeFont = smallFont;
        largeFont.setPointSize(12);
        QFontMetrics largeFm(largeFont);

        // 计算布局
        int padding = 8;
        int topHeight = smallFm.height()+4;
        int contentWidth = rect.width() - 2 * padding;

        // 转换时间戳
        QDateTime timestamp = QDateTime::fromSecsSinceEpoch(msg->timestamp);
        QString timeStr = timestamp.toString("hh:mm:ss");

        // 绘制发送者和时间 (上方小字)
        QString headerText = msg->sender + "  " + timeStr;
        QRect headerRect = rect.adjusted(padding, padding, -padding, -padding);
        headerRect.setHeight(topHeight);

        painter->setFont(smallFont);
        QTextOption headerOption;
        headerOption.setAlignment(isMe ? Qt::AlignRight : Qt::AlignLeft);
        painter->drawText(headerRect, headerText, headerOption);


        // 绘制消息内容 (下方大字)
        QRect contentRect = rect.adjusted(padding, padding + topHeight, -padding, -padding);


        // 使用QTextDocument处理自动换行
        QTextDocument textDoc;
        textDoc.setDefaultFont(largeFont);
        textDoc.setDocumentMargin(0);
        textDoc.setPlainText(msg->content);

        // 设置文本对齐方式
        QTextOption textOption;
        textOption.setWrapMode(QTextOption::WordWrap);
        textOption.setAlignment(isMe ? Qt::AlignRight : Qt::AlignLeft);
        textDoc.setDefaultTextOption(textOption);

        // 设置文本宽度以启用自动换行
        textDoc.setTextWidth(contentRect.width());

        // 保存并平移坐标系
        painter->save();
        painter->translate(contentRect.topLeft());

        // 绘制文本
        QAbstractTextDocumentLayout::PaintContext ctx;
        ctx.palette.setColor(QPalette::Text, isFailed ? QColor(255, 100, 100) : Qt::white);
        textDoc.documentLayout()->draw(painter, ctx);

        // 恢复坐标系
        painter->restore();

        // // 设置对齐方式
        // if (isMe) {
        //     textOption.setAlignment(Qt::AlignRight | Qt::AlignTop);
        // } else {
        //     textOption.setAlignment(Qt::AlignLeft | Qt::AlignTop);
        // }

        // // 发送失败时使用红色文字
        // if (isFailed) {
        //     painter->setPen(QColor(255, 100, 100));
        // }

        // painter->drawText(contentRect, msg->content, textOption);

        // painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        auto msg = qvariant_cast<Message*>(index.data(Qt::DisplayRole));
        if (!msg) return QStyledItemDelegate::sizeHint(option, index);

        // 设置字体
        QFont smallFont = option.font;
        smallFont.setPixelSize(8);
        QFontMetrics smallFm(smallFont);

        QFont largeFont = smallFont;
        largeFont.setPixelSize(12);
        QFontMetrics largeFm(largeFont);

        // 计算尺寸
        int padding = 8;
        int topHeight = smallFm.height();
        int contentWidth = option.rect.width() - 2 * padding;

        if (contentWidth <= 0) contentWidth = 200; // 最小宽度

        // 计算内容高度
        QRect textRect = largeFm.boundingRect(
            QRect(0, 0, contentWidth, 0),
            Qt::TextWordWrap,
            msg->content
            );

        int contentHeight = textRect.height();
        int totalHeight = padding * 3 + topHeight + contentHeight;

        return QSize(option.rect.width(), totalHeight);
    }
};
class MessageModel : public QAbstractItemModel{public:
    using QAbstractItemModel::QAbstractItemModel;
    QList<Message*> messages;
    Qt::DropActions supportedDropActions() const override {
        return Qt::MoveAction;
    }
    int columnCount(const QModelIndex&)const override{return 1;}
    int rowCount(const QModelIndex&)const override{
        return messages.size();
    }
    void append(Message*in_obj){
        beginInsertRows(QModelIndex(),messages.size(),messages.size());
        messages.append(in_obj);
        endInsertRows();
    }
    void getMessages(User* me,ChatObj* chatobj,decltype(ChatSession::messages)*msgset){
        beginResetModel();
        bool is_group = chatobj->is_group;
        messages.clear();
        if (msgset->empty())
            return;
        if(!is_group){
            // 获取时间戳类型的最小/最大值
            long long min_val = std::numeric_limits<long long>::min(); // 替换为实际时间戳类型
            long long max_val = std::numeric_limits<long long>::max();

            // 构造临时键对象
            Message temp_min{me->id, chatobj->id,"", min_val,is_group};
            Message temp_max{me->id, chatobj->id,"", max_val,is_group};

            // 定位范围 [it_low, it_high)
            auto it_low = msgset->lower_bound(&temp_min);
            auto it_high = msgset->upper_bound(&temp_max);

            // 提取结果
            for (auto it = it_low; it != it_high; ++it) {
                messages.push_back(*it);
            }

            //
            swap(temp_min.sender,temp_min.reciver);
            swap(temp_max.sender,temp_max.reciver);
            it_low = msgset->lower_bound(&temp_min);
            it_high = msgset->upper_bound(&temp_max);
            for (auto it = it_low; it != it_high; ++it) {
                messages.push_back(*it);
            }
            std::sort(messages.begin(),messages.end(),[](Message*a,Message*b){
                return a->timestamp<b->timestamp;
            });
        }else {
            for(Message*msg:*msgset){
                if(msg->is_group&&msg->reciver==chatobj->id){
                    messages.append(msg);
                }
            }
            std::sort(messages.begin(),messages.end(),[](Message*a,Message*b){
                return a->timestamp<b->timestamp;
            });
        }
        endResetModel();
    }
    QModelIndex parent(const QModelIndex &index) const override{return QModelIndex{};}
    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override{
        if (!hasIndex(row, column, parent))
            return QModelIndex();
        return createIndex(row,column);
    }
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override{
        return QVariant::fromValue(messages[index.row()]);
    }
    QStringList mimeTypes() const override {
        return {"application/x-qabstractitemmodeldatalist"};
    }
    QMimeData *mimeData(const QModelIndexList &indexes) const override {
        QMimeData *mimeData = new QMimeData();

        // QByteArray rowObjData;
        // QDataStream rowObjData_stream(&rowObjData, QIODevice::WriteOnly);
        // QList<int> objs;

        QByteArray sourceRowsData;
        QDataStream stream(&sourceRowsData, QIODevice::WriteOnly);
        QVector<int> rowList;

        for (const QModelIndex &index : indexes) {
            if (index.isValid()){
                // objs << qvariant_cast<int>(data(index, Qt::DisplayRole));
                rowList.push_back(index.row());
            }
        }
        stream<<rowList;
        // rowObjData_stream<<objs;
        // mimeData->setData("application/x-qabstractitemmodeldatalist", rowObjData);
        mimeData->setData("internalDragRows",sourceRowsData);
        return mimeData;
    }
    Qt::ItemFlags flags(const QModelIndex &index) const override {
        Qt::ItemFlags defaultFlags = QAbstractItemModel::flags(index);
        if (index.isValid())
            return defaultFlags | Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled;
        else
            return defaultFlags | Qt::ItemIsDropEnabled;
    }


    bool dropMimeData(const QMimeData *data, Qt::DropAction action,
                      int row, int column, const QModelIndex &parent) override {
        if (action == Qt::IgnoreAction)
            return true;

        if (!data->hasFormat("application/x-qabstractitemmodeldatalist"))
            return false;

        QStringList newItems = QString::fromUtf8(data->data("application/x-qabstractitemmodeldatalist")).split("\n");

        if(row==-1){
            //当被拖到某个项上方时,row==-1,此时需要通过index来获取被覆盖的行
            row=parent.row()+1;
            if(row==0)//若+1后,row==0,则说明parent.row()==-1,则表示该项被拖到了表格下方的空白区域
                row=messages.size();
        }
        //在data的"internalDragRows"格式中,data()写入了所有被拖动项的索引
        if(data->hasFormat("internalDragRows")){
            QByteArray sourceRowsData=data->data("internalDragRows");
            QDataStream stream(&sourceRowsData, QIODevice::ReadOnly);
            QVector<int>sourceRows;
            stream>>sourceRows;
            moveItems(sourceRows,row);
        }else{
            // beginInsertRows(QModelIndex(), row, row + newItems.size() - 1);
            // for (int i = 0; i < newItems.size(); ++i) {
            //     chatObjs.insert(row + i, newItems[i]);
            // }
            // endInsertRows();
        }
        return true;
    }

    void moveItems(QVector<int>&rowsToMove,int dstRow){
        std::sort(rowsToMove.begin(), rowsToMove.end(), std::greater<int>());
        //处理每一项的移动
        for(int r:rowsToMove){
            //如果该项从上向下拖动,则注意该项被"拿出来"时,对于QList::move来说,目标地址的索引应该-1,因为它看的是最终位置
            //而对于beginMoveRows来说,无论向上还是向下,目标索引都不变,所以下面新添了一个beginDest变量来补偿dstRow的-1
            //对于多项拖动来说,由于是按照先移动大索引再移动小索引的顺序来的,为了保证拖动完后 被拖动项的相对位置不变,要将索引-1以确保上面的项依旧在下面的项的上方
            if(r<dstRow){
                --dstRow;
            }else{
                //如果该项从下向上拖动,则要注意所有dstRow下方的项的索引都+1了,而dstRow上方的不变,为什么是"所有",因为我们移动项目是按照先移动大索引再移动小索引的顺序来的,假如我们没有这么做,则当前拖动项(r)下方的项的索引其实也不会变
                for(int&i:rowsToMove)
                    if(i>dstRow)
                        ++i;
            }
            /*
             beginMoveRows中的目标参数(beginDest)指的是拖拽前目标处的索引位置,
而QList::move的dstRow指的是拖拽后目标的索引位置,因此加了一行三目表达式计算beginDest
用于处理从上向下拖拽时造成的索引变化问题
*/
            int beginDest = (dstRow > r ? dstRow + 1 : dstRow);
            if(r!=beginDest){
                beginMoveRows(QModelIndex(),r,r,QModelIndex(),beginDest);
                messages.move(r,dstRow);
                endMoveRows();
            }

        }
    }
};



#endif // CHATLISTVIEW_H
