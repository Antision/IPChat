#ifndef GEAR_H
#define GEAR_H
#include <QDebug>
class Tooth {
public:
    Tooth() :sliceCount(1) {
        throw std::runtime_error("default constructor should not be called");
    }
    Tooth(Tooth&& t) noexcept :size(t.size), sliceCount(t.sliceCount), space(t.space.load()) {
        sliceArray = t.sliceArray;
        sliceLengthArr = t.sliceLengthArr;
        allocSliceArray = t.allocSliceArray;
        allocSliceArray_size = t.allocSliceArray_size;
        t.sliceArray = nullptr;
        t.sliceLengthArr = nullptr;
        t.allocSliceArray = nullptr;
        t.allocSliceArray_size = 0;
        t.size = 0;
        t.space = 0;
    }
    Tooth(int in_size) :sliceCount(in_size) {
        sliceArray = new uint8_t * [in_size]();
        sliceLengthArr = new unsigned int[in_size];
        space = in_size;
    }
    ~Tooth() {
        if (allocSliceArray) {
            for (int i = 0; i < allocSliceArray_size; ++i) {
                delete[] allocSliceArray[i];
            }
            delete[] allocSliceArray;
        }
        delete[] sliceArray;
        delete[] sliceLengthArr;
    }
    //插入数据指针,这需要该数据在fill前不会销毁,如果插入后空间为0,返回true
    bool insert(int index, uint8_t* data, int in_size) {
        if (sliceArray[index] != nullptr)
            throw std::runtime_error("Duplicate index");
        if (index >= sliceCount)
            throw std::runtime_error("Index out of bounds!");
        if (space == 0)
            throw std::runtime_error("No space left in Tooth!");
        sliceArray[index] = data;
        sliceLengthArr[index] = in_size;
        size += in_size;
        return --space == 0;
    }
    //插入数据指针,齿会将该数据拷贝一份,齿析构时会自动释放
    bool copyAndInsert(int index, uint8_t* data, int in_size) {
        if (!allocSliceArray)
            allocSliceArray = new uint8_t * [sliceCount];
        allocSliceArray[allocSliceArray_size] = new uint8_t[in_size];
        memcpy(allocSliceArray[allocSliceArray_size], data, in_size);
        return insert(index, allocSliceArray[allocSliceArray_size++], in_size);

    }
    bool isFull() const {
        return space == 0;
    }
    size_t fill(uint8_t* dst) const {
        size_t totalFillByteCount = 0;
        for (int i = 0; i < sliceCount; ++i) {
            memcpy(dst + totalFillByteCount, sliceArray[i], sliceLengthArr[i]);
            totalFillByteCount += sliceLengthArr[i];
        }
        return totalFillByteCount;
    }
    unsigned long long size = 0;//记录该齿目前的数据字节总数
    const int sliceCount;//记录该齿有多少个切片
    std::atomic<int> space;//记录该齿还剩多少个切片的空间
    uint8_t** sliceArray = nullptr;
    unsigned int* sliceLengthArr = 0;//记录每个切片的数据长度

    //使用copyAndInsert时:
    int allocSliceArray_size = 0;//记录allocSliceArray的元素数量
    uint8_t** allocSliceArray = nullptr;//记录堆上分配的切片数据指针

};
//用于将任意指针转换为uint8_t*的适配器,主要用于解决char*和uint8_t*之间无法转换的问题
class U8PtrAdapter {
public:
    uint8_t* value;
    template<typename T>
    U8PtrAdapter(T ptr) {
        value = (uint8_t*)ptr;
    }
    template<typename T>
    operator T() {
        return (T)value;
    }
};
class Gear {
public:
    unsigned int shadow = 1024;//距离end有多远才会被认为是一个更新的包(即如果end=3000,shadow=100,begin=2981,此时如果收到一个编号为2980的包,能看出来该包比begin还要旧,但它比end旧20,小于shadow 100,则认为它是一个刚才没到达的包,从begin可知,现在我们不需要这个包了,丢弃它,如果shadow<20,则认为这是一个比end还要新的包,我们将其设为新的end)
    unsigned int maxKeepToothCount = 32;//最多保存多少个齿轮,如果超过这个数量,则删除最旧的齿轮
    std::atomic<unsigned int> begin{ 0 };//最旧包的编号
    unsigned int end = 0;//最新包的编号
    std::map<unsigned int, Tooth> tooth_map;//切片数据
    std::mutex map_mutex;//保护tooth_map的互斥锁
    std::counting_semaphore<UINT_MAX> ready_tooth_count{ 0 };//表示目前可直接读取的begin齿轮
    //向齿轮中插入切片,返回true表示该齿已满
    Gear() {

    }
    //用传入的分配空间函数和被操作对象,来同时完成为对象分配空间并将数据拷贝到对象中的操作
    template<typename T, typename FUNC>
    size_t fill(T obj, FUNC allocFunc) {
        if (ready_tooth_count.try_acquire_for(std::chrono::seconds(60)))
        {
            map_mutex.lock();
            uint8_t* dst = (uint8_t*)allocFunc(obj, tooth_map[begin].size);
            size_t fillByteCount = tooth_map.at(begin).fill(dst);
            tooth_map.erase(begin);
            ++begin;
            map_mutex.unlock();
            return fillByteCount;
        }
        else
            return 0;
    }
    bool indexLessThan(unsigned int a, unsigned int b) {
        int shadow_begin = end - shadow;
        return a - shadow_begin < b - shadow_begin;
    }
    bool isToothExist(unsigned int toothIndex) {
        std::unique_lock<std::mutex> ul(map_mutex);
        return tooth_map.find(toothIndex) != tooth_map.end();
    }
    char send_buffer[65536]; // 用于发送数据的缓冲区
    // 将原始数据切片并发送(该成员函数与Gear对象关联不大,只使用send_buffer成员,并且也只有此成员函数会用到send_buffer)
    template<typename FUNC>
    void sliceAndSend(unsigned int packetIndex, uint8_t* data, size_t size, size_t maxSliceSize, FUNC sendFunc) {
        // 计算切片数量
        size_t sliceCount = (size + maxSliceSize - 1) / maxSliceSize;
        // 检查总长度是否超过缓冲区大小
        if (maxSliceSize > sizeof(send_buffer) - 64) {
            throw std::runtime_error("maxSliceSize is too large");
        }
        for (size_t i = 0; i < sliceCount; ++i) {
            // 计算当前切片大小和源数据位置
            size_t sliceSize = (i == sliceCount - 1) ? (size - i * maxSliceSize) : maxSliceSize;
            uint8_t* sliceData = data + i * maxSliceSize;

            // 在buffer中构建头部
            char* ptr = send_buffer;

            // 写入包索引
            char* end = ptr + sizeof(send_buffer);
            ptr += snprintf(ptr, end - ptr, "%u", packetIndex);
            *ptr++ = '\0'; // 分隔符

            // 写入切片索引
            ptr += snprintf(ptr, end - ptr, "%zu", i);
            *ptr++ = '\0'; // 分隔符

            // 写入切片总数
            ptr += snprintf(ptr, end - ptr, "%zu", sliceCount);
            *ptr++ = '\0'; // 分隔符

            // 计算头部长度
            size_t headerSize = ptr - send_buffer;

            // 复制切片数据到buffer中头部之后的位置
            memcpy(ptr, sliceData, sliceSize);

            // 发送整个buffer（头部+数据）
            sendFunc(U8PtrAdapter(send_buffer), headerSize + sliceSize);

            // // debug
            // auto out = qDebug();
            // out << "packet data:\n";
            // for (int i = 0; i < headerSize + sliceSize; ++i)
            //     if (send_buffer[i] != '\0')
            //         out << send_buffer[i];
            //     else
            //         out << ' ';
            // out << "\n";
        }
    }
    //该函数只能被一个线程调用,否则需要加锁
    //如果begin已满,则返回true,由读取线程调用fill来获取数据
    bool insertSlice(const unsigned int toothIndex, unsigned int toothSliceCount, unsigned int sliceIndex, uint8_t* data, int dataSize, bool ifCopy) {
        map_mutex.lock();
        if(indexLessThan(toothIndex,begin))
            return false;

        bool ret = false;//返回值
        tooth_map.try_emplace(toothIndex, toothSliceCount);
        if (indexLessThan(end, toothIndex) || end == toothIndex)
        {
            end = toothIndex + 1;
            if (end - begin > maxKeepToothCount)
            {
                //这里自动清空过期的齿轮时,不会清空已经可读取的齿轮,因此不用担心autoFill获取到信号量刚准备读取时begin被erase的问题
                //即从ready_tooth_count有剩余资源时到autoFill执行完毕前,这段代码永远不会执行
                unsigned int i;
                for (i = begin; indexLessThan(i, toothIndex); ++i) {
                    std::map<unsigned int, Tooth>::iterator it = tooth_map.find(i);
                    if (it==tooth_map.end())
                        ++begin;
                    else if (it->second.space > 0)
                    {
                        tooth_map.erase(i);
                        ++begin;
                    }
                    else
                        break;
                }
                std::map<unsigned int, Tooth>::iterator it = tooth_map.find(i);
                if (it!=tooth_map.end()&&it->second.space == 0) {
                    ready_tooth_count.release();
                    ret = true;
                }
            }
        }
        if (ifCopy ? tooth_map.at(toothIndex).copyAndInsert(sliceIndex, data, dataSize) : tooth_map.at(toothIndex).insert(sliceIndex, data, dataSize))
        {
            if (toothIndex == begin)
            {
                ready_tooth_count.release();//表示begin现在可以读取了
                ret = true;
            }
        }
        map_mutex.unlock();
        return ret;
    }
    uint8_t recv_buffer[65536];
    // 接收按照Gear协议分片后的数据,并将其插入到Gear中
    /*
    注:gear可以单线程和双线程读取
    单线程读取时,循环调用receiveFunc,返回值为true时,调用fill获取数据
    多线程读取时,可以在一个线程中调用receiveFunc,忽视返回值,并在另一个线程中循环调用fill获取数据
    */
    template<typename RECVOBJ, typename RECVFUNC>
        requires (
            requires(RECVOBJ& obj, RECVFUNC func, uint8_t* buffer, size_t len) {
                { std::invoke(func, obj, U8PtrAdapter{ buffer }, len) } -> std::convertible_to<size_t>;
            }
            )
    bool receiveAndInsert(RECVOBJ& recvobj, RECVFUNC recvFunc, size_t bufferLen, bool ifCopy = true) {
        while (true) {
            size_t receiveLength = std::invoke(recvFunc, recvobj, U8PtrAdapter{ recv_buffer }, bufferLen);
            // size_t receiveLength = (recvobj.*recvFunc)(recv_buffer, bufferLen);
            if (receiveLength == 0||receiveLength == 0xffffffffffffffff)
                continue;
            //int receiveLength = recvfrom(sock, (char*)recv_buffer, 65536, 0,
            //	(sockaddr*)&clientAddr,
            //	&clientAddrLen);

            // 添加健壮的协议解析
            char* end_ptr = nullptr;
            char* start = (char*)recv_buffer;

            unsigned long packetIndex = strtoul(start, &end_ptr, 10);
            if (!end_ptr || *end_ptr != '\0') continue;

            start = end_ptr + 1;
            unsigned long sliceIndex = strtoul(start, &end_ptr, 10);
            if (!end_ptr || *end_ptr != '\0') continue;

            start = end_ptr + 1;
            unsigned long sliceCount = strtoul(start, &end_ptr, 10);
            if (!end_ptr || *end_ptr != '\0') continue;

            uint8_t* data = (uint8_t*)(end_ptr + 1);
            size_t data_size = receiveLength - (data - recv_buffer);

            if (insertSlice(packetIndex, sliceCount, sliceIndex, data, data_size, ifCopy))
                return true;
        }
    }
};
#endif // GEAR_H
