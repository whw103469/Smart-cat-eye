#ifndef RTMP_PUSHER_H
#define RTMP_PUSHER_H
#include <QObject>
#include <QImage>
#include <QString>
#include <thread>
#include <alsa/asoundlib.h>
#include <mutex>
#include <deque>
#include <condition_variable>
#include <chrono>
#include <atomic>
struct AVPacket;
struct AVFormatContext;
struct AVCodecContext;
struct AVStream;
class RtmpPusher : public QObject {
    Q_OBJECT
public:
    explicit RtmpPusher(QObject *parent = nullptr);
    ~RtmpPusher() override;
    bool start(const QString &url);
    void stop();
    void pushVideoFrame(const QImage &img);
    void setMicDevice(const QString &dev);
    void setSampleRate(int sr);
private:
    bool init(const QString &url);
    void release();
    bool encodeVideo(const QImage &img);
    void audioLoop();
    void videoLoop();
    void muxLoop();
    void pushPacket(AVPacket *pkt, int stream_index);
    AVFormatContext *m_fmt;
    AVCodecContext *m_vcodec;
    AVCodecContext *m_acodec;
    struct SwrContext *m_swr;
    struct SwsContext *m_swsVideo;
    AVStream *m_vstream;
    AVStream *m_astream;
    int m_width;
    int m_height;
    int m_fps;
    bool m_running;
    QString m_micDev;
    snd_pcm_t *m_mic;
    std::thread m_audioThread;
    std::thread m_videoThread;
    std::thread m_muxThread;
    int64_t m_audioPts;
    int64_t m_videoPts;
    int m_sampleRate;
    std::mutex m_mux;
    std::deque<QImage> m_vq;
    std::mutex m_vqMutex;
    std::condition_variable m_vqCv;
    std::chrono::steady_clock::time_point m_start;
    double m_frameInterval;
    std::atomic<bool> m_abort;
    static int interruptCb(void *opaque);
    struct PacketItem { AVPacket *pkt; int stream_index; };
    std::deque<PacketItem> m_pkq;
    std::mutex m_pkqMutex;
    std::condition_variable m_pkqCv;
};
#endif
