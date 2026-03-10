#include "rtmp_puller.h"
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
}
RtmpPuller::RtmpPuller(QObject *parent) : QObject(parent), m_running(false), m_play(nullptr), m_fmt(nullptr), m_acodec(nullptr), m_swr(nullptr), m_spkDev(QStringLiteral("default")) { av_log_set_level(AV_LOG_ERROR); }
RtmpPuller::~RtmpPuller() { stop(); }
bool RtmpPuller::start(const QString &url) { if (m_running) return true; m_running = true; m_thread = std::thread([this, url]{ loop(url); }); return true; }
void RtmpPuller::stop() { if (!m_running) return; m_running = false; if (m_thread.joinable()) m_thread.join(); if (m_play) { snd_pcm_drain(m_play); snd_pcm_close(m_play); m_play = nullptr; } if (m_swr) { swr_free(&m_swr); m_swr = nullptr; } if (m_acodec) { avcodec_free_context(&m_acodec); m_acodec = nullptr; } if (m_fmt) { avformat_close_input(&m_fmt); m_fmt = nullptr; } }
void RtmpPuller::setSpeakerDevice(const QString &dev) { m_spkDev = dev; }
void RtmpPuller::loop(const QString &url) {
    if (avformat_open_input(&m_fmt, url.toUtf8().constData(), nullptr, nullptr) < 0) return;
    if (avformat_find_stream_info(m_fmt, nullptr) < 0) return;
    int aidx = -1;
    for (unsigned i = 0; i < m_fmt->nb_streams; ++i) { if (m_fmt->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) { aidx = static_cast<int>(i); break; } }
    if (aidx < 0) return;
    const AVCodec *ac = avcodec_find_decoder(m_fmt->streams[aidx]->codecpar->codec_id); if (!ac) return;
    m_acodec = avcodec_alloc_context3(ac); avcodec_parameters_to_context(m_acodec, m_fmt->streams[aidx]->codecpar);
    if (avcodec_open2(m_acodec, ac, nullptr) < 0) return;
    int err = snd_pcm_open(&m_play, m_spkDev.toUtf8().constData(), SND_PCM_STREAM_PLAYBACK, 0); if (err < 0) return;
    snd_pcm_hw_params_t *p; snd_pcm_hw_params_alloca(&p); snd_pcm_hw_params_any(m_play, p); snd_pcm_hw_params_set_access(m_play, p, SND_PCM_ACCESS_RW_INTERLEAVED); snd_pcm_hw_params_set_format(m_play, p, SND_PCM_FORMAT_S16_LE); unsigned int rate = 48000; snd_pcm_hw_params_set_rate_near(m_play, p, &rate, nullptr); snd_pcm_hw_params_set_channels(m_play, p, 2); snd_pcm_hw_params(m_play, p); snd_pcm_prepare(m_play);
    m_swr = swr_alloc_set_opts(nullptr, AV_CH_LAYOUT_STEREO, AV_SAMPLE_FMT_S16, rate, m_acodec->channel_layout ? m_acodec->channel_layout : AV_CH_LAYOUT_STEREO, m_acodec->sample_fmt, m_acodec->sample_rate ? m_acodec->sample_rate : rate, 0, nullptr);
    if (!m_swr || swr_init(m_swr) < 0) return;
    AVPacket *pkt = av_packet_alloc();
    AVFrame *frm = av_frame_alloc();
    while (m_running && av_read_frame(m_fmt, pkt) >= 0) {
        if (pkt->stream_index != aidx) { av_packet_unref(pkt); continue; }
        int ret = avcodec_send_packet(m_acodec, pkt); av_packet_unref(pkt); if (ret < 0) continue;
        while (ret >= 0) {
            ret = avcodec_receive_frame(m_acodec, frm);
            if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) break;
            if (ret < 0) break;
            int outSamples = swr_get_out_samples(m_swr, frm->nb_samples);
            QVector<int16_t> out(outSamples * 2);
            uint8_t *outData[1] = { reinterpret_cast<uint8_t*>(out.data()) };
            int got = swr_convert(m_swr, outData, outSamples, (const uint8_t**)frm->extended_data, frm->nb_samples);
            if (got > 0) {
                snd_pcm_sframes_t w = snd_pcm_writei(m_play, out.data(), got);
                if (w < 0) snd_pcm_prepare(m_play);
            }
            av_frame_unref(frm);
        }
    }
    av_frame_free(&frm);
    av_packet_free(&pkt);
}
