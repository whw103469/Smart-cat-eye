#ifndef RTMP_PULLER_H
#define RTMP_PULLER_H
#include <QObject>
#include <QString>
#include <thread>
#include <alsa/asoundlib.h>
struct AVFormatContext;
struct AVCodecContext;
struct SwrContext;
class RtmpPuller : public QObject {
    Q_OBJECT
public:
    explicit RtmpPuller(QObject *parent = nullptr);
    ~RtmpPuller() override;
    bool start(const QString &url);
    void stop();
    void setSpeakerDevice(const QString &dev);
private:
    void loop(const QString &url);
    bool m_running;
    std::thread m_thread;
    snd_pcm_t *m_play;
    AVFormatContext *m_fmt;
    AVCodecContext *m_acodec;
    SwrContext *m_swr;
    QString m_spkDev;
};
#endif
