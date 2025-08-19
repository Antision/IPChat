#include "pch.h"
#include "Talker.h"
using namespace std;
//记录上次调用get接收消息时收到的字符数
std::vector<std::string> Talker::get() {
    if (is_closed) return {}; // 连接已关闭时直接返回空列表

    char recv_buffer[1024];
    std::vector<std::string> ret;

    // 接收新数据
    int recvnum = ::recv(TargetSocket, recv_buffer, sizeof(recv_buffer), 0);

    // 处理接收错误
    if (recvnum < 0) {
        // 可根据具体需求添加错误处理，这里直接返回空列表
        return {};
    }

    // 处理连接关闭
    if (recvnum == 0) {
        is_closed = true;
        // 将缓存中的剩余数据作为最后一条消息
        if (!buffer_remaining.empty()) {
            ret.push_back(std::move(buffer_remaining));
            buffer_remaining.clear();
        }
        return ret;
    }

    // 将新数据追加到缓存
    buffer_remaining.append(recv_buffer, recvnum);

    // 分割完整消息行
    size_t start_pos = 0;
    size_t newline_pos;
    while ((newline_pos = buffer_remaining.find('\n', start_pos)) != std::string::npos) {
        // 提取一行（不包括换行符）
        ret.push_back(buffer_remaining.substr(start_pos, newline_pos - start_pos));
        start_pos = newline_pos + 1;
    }

    // 处理剩余的不完整数据
    if (start_pos > 0) {
        if (start_pos < buffer_remaining.size()) {
            // 保留剩余的不完整数据
            buffer_remaining = buffer_remaining.substr(start_pos);
        }
        else {
            // 所有数据都是完整的，清空缓存
            buffer_remaining.clear();
        }
    }

    return ret;
}


std::vector<std::string> split(const std::string& str, const std::string& delimiter = " ") {
    std::vector<std::string> tokens;
    if (str.empty()) return tokens;  // 空输入直接返回空vector

    size_t start = 0;  // 子串起始位置
    size_t end = str.find(delimiter);  // 查找第一个分隔符

    while (end != std::string::npos) {
        // 提取当前子串并加入结果
        tokens.push_back(str.substr(start, end - start));
        // 跳过已处理的分隔符，计算下一个子串起始位置
        start = end + delimiter.length();
        // 查找下一个分隔符
        end = str.find(delimiter, start);
    }
    // 添加最后一个子串（分隔符之后的部分）
    tokens.push_back(str.substr(start));
    return tokens;
}