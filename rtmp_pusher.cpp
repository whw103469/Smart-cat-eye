#include "rtmp_pusher.h"
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
}
RtmpPusher::RtmpPusher(QObject *parent) : QObject(parent), m_fmt(nullptr), m_vcodec(nullptr), m_acodec(nullptr), m_swr(nullptr), m_swsVideo(nullptr), m_vstream(nullptr), m_astream(nullptr), m_width(640), m_height(480), m_fps(15), m_running(false), m_micDev(QStringLiteral("default")), m_mic(nullptr), m_audioPts(0), m_videoPts(0), m_sampleRate(48000), m_frameInterval(0.0) { av_log_set_level(AV_LOG_ERROR); }
RtmpPusher::~RtmpPusher() { stop(); }
void RtmpPusher::setMicDevice(const QString &dev) { m_micDev = dev; }
void RtmpPusher::setSampleRate(int sr) { m_sampleRate = sr; }
bool RtmpPusher::start(const QString &url) { if (m_running) return true; if (!init(url)) return false; m_running = true; m_audioThread = std::thread([this]{ audioLoop(); }); m_videoThread = std::thread([this]{ videoLoop(); }); m_muxThread = std::thread([this]{ muxLoop(); }); return true; }
void RtmpPusher::stop() {
    if (!m_running) return;
    m_abort.store(true);
    m_running = false;
    if (m_mic) snd_pcm_abort(m_mic);
    m_vqCv.notify_all();
    m_pkqCv.notify_all();
    if (m_audioThread.joinable()) m_audioThread.join();
    if (m_videoThread.joinable()) m_videoThread.join();
    if (m_muxThread.joinable()) m_muxThread.join();
    release();
}
bool RtmpPusher::init(const QString &url) {
    const AVCodec *v = avcodec_find_encoder_by_name("h264_rkmpp"); if (!v) v = avcodec_find_encoder(AV_CODEC_ID_H264); if (!v) return false;
    const AVCodec *a = avcodec_find_encoder(AV_CODEC_ID_AAC); if (!a) return false;
    if (avformat_alloc_output_context2(&m_fmt, nullptr, "flv", url.toUtf8().constData()) < 0) return false;
    m_abort.store(false);
    m_fmt->interrupt_callback.callback = &RtmpPusher::interruptCb;
    m_fmt->interrupt_callback.opaque = this;
    m_vstream = avformat_new_stream(m_fmt, v); if (!m_vstream) return false;
    m_astream = avformat_new_stream(m_fmt, a); if (!m_astream) return false;
    m_vcodec = avcodec_alloc_context3(v); if (!m_vcodec) return false;
    m_vcodec->codec_id = v->id; m_vcodec->bit_rate = 3000000; m_vcodec->width = m_width; m_vcodec->height = m_height; m_vcodec->time_base = AVRational{1, m_fps}; m_vcodec->framerate = AVRational{m_fps,1}; m_vcodec->gop_size = m_fps; m_vcodec->max_b_frames = 0; m_vcodec->pix_fmt = AV_PIX_FMT_YUV420P;
    if (m_fmt->oformat->flags & AVFMT_GLOBALHEADER) m_vcodec->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    av_opt_set(m_vcodec->priv_data, "preset", "veryfast", 0);
    av_opt_set(m_vcodec->priv_data, "tune", "zerolatency", 0);
    if (avcodec_open2(m_vcodec, v, nullptr) < 0) return false;
    if (avcodec_parameters_from_context(m_vstream->codecpar, m_vcodec) < 0) return false;
    m_vstream->time_base = m_vcodec->time_base;
    m_acodec = avcodec_alloc_context3(a); if (!m_acodec) return false;
    m_acodec->codec_id = a->id; m_acodec->bit_rate = 128000; m_acodec->sample_fmt = AV_SAMPLE_FMT_FLTP; m_acodec->sample_rate = m_sampleRate; m_acodec->channel_layout = AV_CH_LAYOUT_STEREO; m_acodec->channels = 2; m_acodec->time_base = AVRational{1, m_acodec->sample_rate};
    if (m_fmt->oformat->flags & AVFMT_GLOBALHEADER) m_acodec->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    if (avcodec_open2(m_acodec, a, nullptr) < 0) return false;
    if (avcodec_parameters_from_context(m_astream->codecpar, m_acodec) < 0) return false;
    m_astream->time_base = m_acodec->time_base;
    if (!(m_fmt->oformat->flags & AVFMT_NOFILE)) {
        if (avio_open2(&m_fmt->pb, url.toUtf8().constData(), AVIO_FLAG_WRITE, &m_fmt->interrupt_callback, nullptr) < 0) return false;
    }
    if (avformat_write_header(m_fmt, nullptr) < 0) return false;
    m_swr = swr_alloc_set_opts(nullptr, AV_CH_LAYOUT_STEREO, AV_SAMPLE_FMT_FLTP, m_acodec->sample_rate, AV_CH_LAYOUT_STEREO, AV_SAMPLE_FMT_S16, m_acodec->sample_rate, 0, nullptr);
    if (!m_swr || swr_init(m_swr) < 0) return false;
    int err = snd_pcm_open(&m_mic, m_micDev.toUtf8().constData(), SND_PCM_STREAM_CAPTURE, 0);
    if (err < 0) { err = snd_pcm_open(&m_mic, "default", SND_PCM_STREAM_CAPTURE, 0); if (err < 0) return false; }
    snd_pcm_hw_params_t *p; snd_pcm_hw_params_alloca(&p); snd_pcm_hw_params_any(m_mic, p); snd_pcm_hw_params_set_access(m_mic, p, SND_PCM_ACCESS_RW_INTERLEAVED); snd_pcm_hw_params_set_format(m_mic, p, SND_PCM_FORMAT_S16_LE); unsigned int rate = m_acodec->sample_rate; snd_pcm_hw_params_set_rate_near(m_mic, p, &rate, nullptr); snd_pcm_hw_params_set_channels(m_mic, p, 2); snd_pcm_hw_params(m_mic, p); snd_pcm_prepare(m_mic);
    m_swsVideo = sws_getContext(m_width, m_height, AV_PIX_FMT_BGRA, m_width, m_height, m_vcodec->pix_fmt, SWS_BILINEAR, nullptr, nullptr, nullptr);
    m_start = std::chrono::steady_clock::now();
    m_frameInterval = 1.0 / static_cast<double>(m_fps);
    return true;
}
void RtmpPusher::release() {
    if (m_fmt) { av_write_trailer(m_fmt); }
    if (m_vcodec) { avcodec_free_context(&m_vcodec); m_vcodec = nullptr; }
    if (m_acodec) { avcodec_free_context(&m_acodec); m_acodec = nullptr; }
    if (m_swr) { swr_free(&m_swr); m_swr = nullptr; }
    if (m_swsVideo) { sws_freeContext(m_swsVideo); m_swsVideo = nullptr; }
    if (m_fmt) { if (!(m_fmt->oformat->flags & AVFMT_NOFILE) && m_fmt->pb) avio_closep(&m_fmt->pb); avformat_free_context(m_fmt); m_fmt = nullptr; }
    if (m_mic) { snd_pcm_drain(m_mic); snd_pcm_close(m_mic); m_mic = nullptr; }
}
bool RtmpPusher::encodeVideo(const QImage &img) {
    if (!m_running || !m_vcodec || !m_vstream) return false;
    if (!m_swsVideo) return false;
    AVFrame *f = av_frame_alloc(); if (!f) { return false; }
    f->format = m_vcodec->pix_fmt; f->width = m_width; f->height = m_height;
    if (av_frame_get_buffer(f, 32) < 0) { av_frame_free(&f); return false; }
    QImage s = img.convertToFormat(QImage::Format_RGB32);
    const uint8_t *inData[1] = { s.bits() }; int inLinesize[1] = { s.bytesPerLine() };
    if (sws_scale(m_swsVideo, inData, inLinesize, 0, m_height, f->data, f->linesize) <= 0) { av_frame_free(&f); return false; }
    auto now = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(now - m_start).count();
    int64_t idx = static_cast<int64_t>(sec / m_frameInterval);
    if (idx < m_videoPts) idx = m_videoPts;
    f->pts = idx;
    m_videoPts = idx + 1;
    int ret = avcodec_send_frame(m_vcodec, f); if (ret < 0) { av_frame_free(&f); return false; }
    AVPacket *pkt = av_packet_alloc();
    while (ret >= 0) {
        ret = avcodec_receive_packet(m_vcodec, pkt);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) break;
        else if (ret < 0) { av_packet_free(&pkt); av_frame_free(&f); return false; }
        pkt->stream_index = m_vstream->index;
        av_packet_rescale_ts(pkt, m_vcodec->time_base, m_vstream->time_base);
        AVPacket *copy = av_packet_alloc();
        if (!copy) { av_packet_unref(pkt); break; }
        av_packet_move_ref(copy, pkt);
        pushPacket(copy, copy->stream_index);
        av_packet_unref(pkt);
    }
    av_packet_free(&pkt);
    av_frame_free(&f);
    return true;
}
void RtmpPusher::audioLoop() {
    const int inSamples = m_acodec->frame_size ? m_acodec->frame_size : 1024;
    QVector<int16_t> pcm(inSamples * 2);
    while (m_running) {
        snd_pcm_sframes_t r = snd_pcm_readi(m_mic, pcm.data(), inSamples);
        if (r == -EAGAIN) { snd_pcm_prepare(m_mic); continue; }
        if (r <= 0) { snd_pcm_prepare(m_mic); continue; }
        AVFrame *f = av_frame_alloc();
        f->nb_samples = r;
        f->format = m_acodec->sample_fmt;
        f->channel_layout = m_acodec->channel_layout;
        if (av_frame_get_buffer(f, 0) < 0) { av_frame_free(&f); continue; }
        const uint8_t *inData[1] = { reinterpret_cast<const uint8_t*>(pcm.data()) };
        swr_convert(m_swr, f->data, r, inData, r);
        f->pts = m_audioPts;
        m_audioPts += r;
        int ret = avcodec_send_frame(m_acodec, f);
        AVPacket *pkt = av_packet_alloc();
        while (ret >= 0) {
            ret = avcodec_receive_packet(m_acodec, pkt);
            if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) break;
            if (ret < 0) break;
            pkt->stream_index = m_astream->index;
            av_packet_rescale_ts(pkt, m_acodec->time_base, m_astream->time_base);
            AVPacket *copy = av_packet_alloc();
            if (!copy) { av_packet_unref(pkt); break; }
            av_packet_move_ref(copy, pkt);
            pushPacket(copy, copy->stream_index);
            av_packet_unref(pkt);
        }
        av_packet_free(&pkt);
        av_frame_free(&f);
    }
}
void RtmpPusher::pushVideoFrame(const QImage &img) {
    if (!m_running) return;
    {
        std::lock_guard<std::mutex> lk(m_vqMutex);
        if (m_vq.size() > 5) m_vq.pop_front();
        m_vq.push_back(img.copy());
    }
    m_vqCv.notify_one();
}
void RtmpPusher::videoLoop() {
    while (m_running) {
        QImage img;
        {
            std::unique_lock<std::mutex> lk(m_vqMutex);
            m_vqCv.wait(lk, [this]{ return !m_running || !m_vq.empty(); });
            if (!m_running) break;
            img = m_vq.front();
            m_vq.pop_front();
        }
        encodeVideo(img);
    }
}
int RtmpPusher::interruptCb(void *opaque) {
    auto *self = static_cast<RtmpPusher*>(opaque);
    return self->m_abort.load() ? 1 : 0;
}

void RtmpPusher::pushPacket(AVPacket *pkt, int stream_index) {
    if (!pkt) return;
    std::lock_guard<std::mutex> lk(m_pkqMutex);
    if (m_pkq.size() > 50) { // 防止长队列拉高延迟
        auto old = m_pkq.front();
        if (old.pkt) av_packet_free(&old.pkt);
        m_pkq.pop_front();
    }
    m_pkq.push_back(PacketItem{pkt, stream_index});
    m_pkqCv.notify_one();
}

void RtmpPusher::muxLoop() {
    while (m_running || !m_pkq.empty()) {
        PacketItem item{nullptr, -1};
        {
            std::unique_lock<std::mutex> lk(m_pkqMutex);
            m_pkqCv.wait(lk, [this]{ return !m_running || !m_pkq.empty(); });
            if (!m_running && m_pkq.empty()) break;
            item = m_pkq.front();
            m_pkq.pop_front();
        }
        if (!item.pkt) continue;
        {
            std::lock_guard<std::mutex> g(m_mux);
            av_interleaved_write_frame(m_fmt, item.pkt);
        }
        av_packet_free(&item.pkt);
    }
}
