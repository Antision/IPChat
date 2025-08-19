#include "videochatwindow.h"
#include "ui_videochatwindow.h"
#include "threadpool.h"
#include "pch.h"


VideoChatWindow::VideoChatWindow(ChatObj* in_chater, ChatSession *in_session)
    :session(in_session),ui(new Ui::videoChatWindow)
{
    ui->setupUi(this);
    AVDeviceInfoList* devList = nullptr;
    QStringList deviceNames;
    // video4windows2 是 Windows 的视频输入设备
    if (avdevice_list_input_sources(av_find_input_format("dshow"), nullptr, nullptr, &devList) >= 0) {
        for (int i = 0; i < devList->nb_devices; ++i) {
            QString name = devList->devices[i]->device_description;
            deviceNames << name;
        }
        avdevice_free_list_devices(&devList);
    }
    ui->videoDevice_cbb->addItems(deviceNames);
    videoWidgetWid = ui->videoWidget->winId();
    setWindowTitle(QString("chat with %1").arg(in_chater->id));
}
void VideoChatWindow::videoSendingThreadFunc()
{
    try{
        QString videoDeviceName = ui->videoDevice_cbb->currentText();
        for(int waitCount=0;!session->holeReady;++waitCount){
            if(waitCount>20)
                throw std::runtime_error("hole punching seems to be uncompletable");
            QThread::msleep(1000);
        }

        const AVInputFormat* videoFmt = av_find_input_format("dshow");
        QString videoParam = QString("video=%1").arg(videoDeviceName);
        AVFormatContext* videoCtx = nullptr;
        avformat_open_input(&videoCtx, videoParam.toUtf8().constData(), videoFmt, nullptr);
        avformat_find_stream_info(videoCtx, nullptr);
        //找到摄像头的视频流,并根据流信息获取摄像头视频包的解码器
        int video_stream_index = -1;
        AVCodecParameters *codecpar = NULL;
        for (int i = 0; i < videoCtx->nb_streams; i++) {
            if (videoCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
                video_stream_index = i;
                codecpar = videoCtx->streams[i]->codecpar;
                break;
            }
        }
        if(video_stream_index == -1)
            throw std::runtime_error("Could not find video stream in selected device");
        AVStream* video_stream = videoCtx->streams[video_stream_index];

        //摄像头数据解码器
        const AVCodec *decoder = avcodec_find_decoder(codecpar->codec_id);
        AVCodecContext *dec_ctx = avcodec_alloc_context3(decoder);
        avcodec_parameters_to_context(dec_ctx, codecpar);// 将流参数复制到解码器上下文
        avcodec_open2(dec_ctx, decoder, NULL);

        // // 获取输入视频流的尺寸
        // const int input_width = dec_ctx->width;
        // const int input_height = dec_ctx->height;

        // // AVRational frame_rate = dec_ctx->framerate;//debug
        // // AVRational frame_rate ={10,1};
        AVRational frame_rate = dec_ctx->framerate = video_stream->avg_frame_rate;
        const AVPixelFormat input_pix_fmt = dec_ctx->pix_fmt;

        //读取视频通话界面设置的参数,调整画面尺寸和帧率
        SwsContext *sws=nullptr;
        int adjusted_width=dec_ctx->width;
        int adjusted_height=dec_ctx->height;
        if(abs(ui->scaleSlider->value()-50)>3){
            adjusted_width=dec_ctx->width*(1.98*ui->scaleSlider->value()+1)/100;
            adjusted_height=dec_ctx->height*(1.98*ui->scaleSlider->value()+1)/100;
            //分配重采样上下文
            sws = sws_getContext(
                dec_ctx->width, dec_ctx->height, dec_ctx->pix_fmt,
                adjusted_width, adjusted_height, dec_ctx->pix_fmt,
                SWS_BILINEAR, NULL, NULL, NULL);
            if (!sws)
                throw std::runtime_error("sws_getContext failed");

            // 宽高对齐到 16 的倍数 (向上取整)
            auto align16 = [](int value) {
                return (value + 15) & ~15; // 等价于 ceil(value / 16.0) * 16
            };

            adjusted_width  = align16(adjusted_width);
            adjusted_height = align16(adjusted_height);

            // 防止过小
            adjusted_width  = std::max(16, adjusted_width);
            adjusted_height = std::max(16, adjusted_height);
        }

        // int adjusted_width=input_width;//debug
        // int adjusted_height=input_height;
        //将视频数据通过tcp连接发到对面,让对面能识别我的视频
        QMetaObject::invokeMethod(session, "send",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, QString("+V%1;%2;%3;%4;%5;%6;%7\n").arg(session->me->id).arg(session->currentVideoChater->id)
                                                                                            .arg(adjusted_width).arg(adjusted_height).arg(input_pix_fmt).arg(frame_rate.num).arg(frame_rate.den)));
        //找到h264编码器
        const AVCodec* enc = avcodec_find_encoder(AV_CODEC_ID_H264);
        AVCodecContext* enc_ctx = avcodec_alloc_context3(enc);

        enc_ctx->width = adjusted_width; enc_ctx->height = adjusted_height;
        enc_ctx->time_base = {frame_rate.den,frame_rate.num}; enc_ctx->framerate = frame_rate;
        enc_ctx->pix_fmt = input_pix_fmt;
        avcodec_open2(enc_ctx, enc, nullptr);

        //初始化packet和frame
        AVPacket* pkt = av_packet_alloc();
        AVFrame* frame = av_frame_alloc();
        // frame->format = enc_ctx->pix_fmt;
        // frame->width = enc_ctx->width;
        // frame->height = enc_ctx->height;
        AVFrame *sws_frame=nullptr;
        if(sws){
            sws_frame = av_frame_alloc();
            sws_frame->format = enc_ctx->pix_fmt;
            sws_frame->width  = enc_ctx->width;
            sws_frame->height = enc_ctx->height;
            av_image_alloc(sws_frame->data, sws_frame->linesize, sws_frame->width, sws_frame->height, enc_ctx->pix_fmt, 32);
        }

        AVPacket* sendPkt=nullptr;//要发送过去的视频包,其buffer不能立刻销毁,因为要通过invokeMethod方法发送过去
        // session->stopHolePunch();//停止打洞,准备发送视频包
        QMetaObject::invokeMethod(session, "stopHolePunch",Qt::QueuedConnection);

        unsigned int packetIndex=0xffffffff;
        while (work_flag) {
            if (av_read_frame(videoCtx, pkt) >= 0) {
                if (pkt->stream_index != video_stream_index) {//不是我想要的视频包,直接unref
                    av_packet_unref(pkt);
                    continue;
                }
                avcodec_send_packet(dec_ctx, pkt);//解码摄像头原始数据包
                av_packet_unref(pkt);
                int ret;
                while ((ret = avcodec_receive_frame(dec_ctx, frame)) >= 0){//获得原始帧
                    if(sws){
                        sws_scale(sws,
                                  (const uint8_t * const*)frame->data, frame->linesize,
                                  0, frame->height,
                                  sws_frame->data, sws_frame->linesize);
                        ++sws_frame->pts;
                        if (ret = avcodec_send_frame(enc_ctx, sws_frame); ret< 0&&ret!=AVERROR(EAGAIN)&&ret!=AVERROR_EOF)//将帧发送至h264编码器
                            throw std::runtime_error(av_err2str(ret));
                    }else{
                        if (ret = avcodec_send_frame(enc_ctx, frame); ret< 0&&ret!=AVERROR(EAGAIN)&&ret!=AVERROR_EOF)//将帧发送至h264编码器
                            throw std::runtime_error(av_err2str(ret));
                    }
                    av_frame_unref(frame);//释放帧
                    //准备好接收编码后数据的视频包
                    if(!sendPkt)
                        sendPkt = av_packet_alloc();
                    while(true){
                        //获取编码的h264包
                        if(avcodec_receive_packet(enc_ctx,sendPkt)==0){

                            QMetaObject::invokeMethod(session, "udpSendAVPacket",
                                                      Qt::QueuedConnection,
                                                      Q_ARG(AVPacket*, sendPkt),
                                                      Q_ARG(int, ++packetIndex));
                            sendPkt = av_packet_alloc();
                        }else{
                            break;
                        }
                    }
                }
                if (ret != AVERROR(EAGAIN) && ret != AVERROR_EOF) {
                    throw std::runtime_error(av_err2str(ret));
                }
            }
        }
    }
    catch(std::runtime_error e){
        qDebug()<<QString("[VideoChatWindow::videoSendingThreadFunc]:%1").arg(e.what());
    }
}

void VideoChatWindow::videoRecivingThreadFunc()
{
    // int startDataReciveCount=0;//实际收到的有效数据包裹计数,收到一个非空包则+1,收到空包则-1,当大于10后,再收到空包就认为是视频终止,小于-50则认为连接失败
    QUdpSocket& socket = session->udpSocket;
    try{
        // 设置必要属性：
        SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetPointerProperty(props, SDL_PROP_WINDOW_CREATE_WIN32_HWND_POINTER, (void*)videoWidgetWid);
        SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_OPENGL_BOOLEAN, true); // 如果用 OpenGL
        SDL_Window* win = SDL_CreateWindowWithProperties(props);
        VideoInfo video_info = videoInfo.get();
        SDL_Init(SDL_INIT_AUDIO|SDL_INIT_VIDEO);
        // SDL_Window* win = SDL_CreateWindow("hello", video_info.width,video_info.height, SDL_WINDOW_RESIZABLE);
        SDL_Renderer* rend = SDL_CreateRenderer(win,nullptr);
        SDL_Texture* tex = SDL_CreateTexture(rend, SDL_PIXELFORMAT_IYUV, SDL_TEXTUREACCESS_STREAMING,video_info.width,video_info.height);

        const AVCodec* dec = avcodec_find_decoder(AV_CODEC_ID_H264);
        AVCodecContext* dec_ctx = avcodec_alloc_context3(dec);
        dec_ctx->width = video_info.width;
        dec_ctx->height = video_info.height;
        dec_ctx->framerate = video_info.frameRate;
        dec_ctx->pix_fmt = AV_PIX_FMT_YUV420P;

        avcodec_open2(dec_ctx, dec, nullptr);

        AVPacket* pkt = av_packet_alloc();
        AVFrame* frame = av_frame_alloc();
        auto packetAllocFunc = [](AVPacket* pkt, unsigned int size)->uint8_t* {
            av_new_packet(pkt, size);
            return pkt->data;
        };
        auto udpRecvFunc = std::bind(&QUdpSocket::readDatagram,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,nullptr,nullptr);
        // auto udpRecvFunc = [](QUdpSocket& socket,char *data, qint64 maxlen)->size_t{
        //     size_t readlen = socket.readDatagram(data,maxlen);
        //     return readlen;
        // };
        while(work_flag){
            av_packet_unref(pkt);
            if(session->gear.receiveAndInsert(session->udpSocket,udpRecvFunc,65536,true)){
                static int sc=0;
                session->gear.fill(pkt,packetAllocFunc);
                int ret;
                if (ret = avcodec_send_packet(dec_ctx, pkt); ret< 0&&ret!=AVERROR(EAGAIN)&&ret!=AVERROR_EOF)//将帧发送至h264编码器
                    throw std::runtime_error(av_err2str(ret));

                while(avcodec_receive_frame(dec_ctx, frame)==0){
                    SDL_UpdateYUVTexture(tex,nullptr,
                                         frame->data[0],frame->linesize[0],
                                         frame->data[1],frame->linesize[1],
                                         frame->data[2],frame->linesize[2]);
                    SDL_RenderClear(rend);
                    SDL_RenderTexture(rend,tex,nullptr,nullptr);
                    SDL_RenderPresent(rend);
                }
            }else{
                throw std::runtime_error("Unable to receive the UDP packet from the other side");
            }
        }
        SDL_DestroyTexture(tex);
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
    }catch(std::exception e){
        // emit exceptionHappend(e.what());
        qDebug()<<"[VideoChatWindow::videoRecivingThreadFunc]:"<<e.what();
    }
}

void VideoChatWindow::pause(){
    work_flag=false;
}

void VideoChatWindow::start()
{
    work_flag=true;
    thread_pool.add(&VideoChatWindow::videoSendingThreadFunc,this);
    thread_pool.add(&VideoChatWindow::videoRecivingThreadFunc,this);
}

VideoChatWindow::~VideoChatWindow()
{
    delete ui;
}

void VideoChatWindow::showException(QString str){
    QMessageBox::warning(nullptr,"",str);
}

void VideoChatWindow::on_startButton_clicked()
{
    if(work_flag){
        pause();
        ui->startButton->setText("Start");
    }
    else{
        start();
        ui->startButton->setText("Pause");
    }
}


