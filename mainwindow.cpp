#include "mainwindow.h"
#include "rtmp_pusher.h"
#include "rtmp_puller.h"
#include "config.h"
#include "sensorwatcher.h"
#include "facereco.h"
#include "cloudmsgclient.h"
#include "powermanager.h"
#include "../Camera/videocapture.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QImage>
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), m_view(new QLabel(this)), m_btnStart(new QPushButton(QStringLiteral("开始推流"), this)), m_btnStop(new QPushButton(QStringLiteral("停止推流"), this)), m_pusher(new RtmpPusher(this)), m_puller(new RtmpPuller(this)), m_sensor(new SensorWatcher(this)), m_reco(new FaceReco(this)), m_cloud(new CloudMsgClient(this)), m_state(Sleeping), m_pm(new PowerManager(this)) {
    setupUi();
    VideoCapture *cap = new VideoCapture(this);
    connect(cap, &VideoCapture::frameCaptured, this, &MainWindow::handleFrame);
    cap->startCapture(QStringLiteral("/dev/video10"), 640, 480, 15);
    cap->start();
    m_pusher->setMicDevice(QStringLiteral("plughw:CARD=Pro,DEV=0"));
    m_pusher->setSampleRate(48000);
    m_puller->setSpeakerDevice(QStringLiteral("hw:0,0"));
    connect(m_btnStart, &QPushButton::clicked, this, &MainWindow::handleStart);
    connect(m_btnStop, &QPushButton::clicked, this, &MainWindow::handleStop);
    m_sensor->setGpioPath(QStringLiteral("/sys/class/gpio/gpio3/value"));
    connect(m_sensor, &SensorWatcher::personDetected, this, &MainWindow::onSensor);
    m_sensor->start();
    connect(m_cloud, &CloudMsgClient::remoteViewRequested, this, &MainWindow::onRemoteStart);
    connect(m_cloud, &CloudMsgClient::remoteExitRequested, this, &MainWindow::onRemoteExit);
    m_cloud->start();
    m_pm->enterLightSleep();
}
MainWindow::~MainWindow() {}
void MainWindow::setupUi() {
    QWidget *c = new QWidget(this);
    setCentralWidget(c);
    QVBoxLayout *vl = new QVBoxLayout(c);
    m_view->setAlignment(Qt::AlignCenter);
    m_view->setStyleSheet(QStringLiteral("background:#222; color:#ddd;"));
    vl->addWidget(m_view, 1);
    QHBoxLayout *hl = new QHBoxLayout;
    hl->addStretch(1);
    hl->addWidget(m_btnStart);
    hl->addWidget(m_btnStop);
    hl->addStretch(1);
    vl->addLayout(hl);
}
void MainWindow::handleFrame(const QImage &img) {
    QPixmap p = QPixmap::fromImage(img).scaled(m_view->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_view->setPixmap(p);
    if (m_state == Streaming) m_pusher->pushVideoFrame(img);
    m_last = img.copy();
}
void MainWindow::handleStart() {
    startStream();
}
void MainWindow::handleStop() {
    stopStream();
}
void MainWindow::shutdown() {
    stopStream();
}
void MainWindow::startStream() {
    if (m_state != Streaming) {
        m_pm->exitLightSleep();
        m_pusher->start(BuildPushUrl());
        m_puller->start(BuildPullUrl());
        m_state = Streaming;
    }
}
void MainWindow::stopStream() {
    if (m_state == Streaming) {
        m_pusher->stop();
        m_puller->stop();
        m_state = AwakeIdle;
    }
}
void MainWindow::unlock() {}
void MainWindow::sleep() { m_state = Sleeping; }
void MainWindow::onSensor() {
    if (m_state == Sleeping) m_state = AwakeIdle;
    m_pm->exitLightSleep();
    FaceReco::Result r = m_reco->recognize(m_last);
    if (r == FaceReco::Known) {
        unlock();
        stopStream();
    } else if (r == FaceReco::Unknown) {
        m_cloud->publishStranger();
        startStream();
    }
}
void MainWindow::onRemoteStart() {
    if (m_state == Sleeping) m_state = AwakeIdle;
    if (m_state != Streaming) startStream();
}
void MainWindow::onRemoteExit() {
    stopStream();
    sleep();
    m_pm->enterLightSleep();
}
