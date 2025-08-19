#include "chatsession.h"


QVector<QString> ChatSession::get(bool block) {
    // std::unique_lock<std::mutex> ul(get_mt);
    if (is_closed) return {}; // 连接已关闭时直接返回空列表
    if(block&&!socket.waitForReadyRead(120000)){
        return {};
    }
    QVector<QString> ret;
    QByteArray data = socket.readAll();
    QString recv_buffer=QString::fromUtf8(data);

    // 将新数据追加到缓存
    buffer_remaining.append(recv_buffer);

    // 分割完整消息行
    size_t start_pos = 0;
    size_t newline_pos;
    while ((newline_pos = buffer_remaining.indexOf('\n', start_pos)) != -1) {
        // 提取一行（不包括换行符）
        ret.push_back(buffer_remaining.mid(start_pos, newline_pos - start_pos));
        start_pos = newline_pos + 1;
    }

    // 处理剩余的不完整数据
    if (start_pos > 0) {
        if (start_pos < buffer_remaining.size()) {
            // 保留剩余的不完整数据
            buffer_remaining = buffer_remaining.mid(start_pos);
        }
        else {
            // 所有数据都是完整的，清空缓存
            buffer_remaining.clear();
        }
    }
    return ret;
}


QVector<QString> split(const QString& str, const QString& delimiter = " ") {
    QVector<QString> tokens;
    if (str.isEmpty()) return tokens;  // 空输入直接返回空vector

    size_t start = 0;  // 子串起始位置
    size_t end = str.indexOf(delimiter);  // 查找第一个分隔符

    while (end != -1) {
        // 提取当前子串并加入结果
        tokens.push_back(str.mid(start, end - start));
        // 跳过已处理的分隔符，计算下一个子串起始位置
        start = end + delimiter.length();
        // 查找下一个分隔符
        end = str.indexOf(delimiter, start);
    }
    // 添加最后一个子串（分隔符之后的部分）
    tokens.push_back(str.mid(start));
    return tokens;
}
