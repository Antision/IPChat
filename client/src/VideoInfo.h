#ifndef VIDEOINFO_H
#define VIDEOINFO_H
struct VideoInfo{
    int width;
    int height;
    AVPixelFormat pixelFormat;
    AVRational frameRate;
};
#endif // VIDEOINFO_H
