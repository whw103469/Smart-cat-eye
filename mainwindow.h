#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
class SensorWatcher;
class FaceReco;
class CloudMsgClient;
class PowerManager;
class RtmpPusher;
class RtmpPuller;
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
public slots:
    void shutdown();
private slots:
    void handleStart();
    void handleStop();
    void handleFrame(const QImage &img);
    void onSensor();
    void onRemoteStart();
    void onRemoteExit();
private:
    void setupUi();
    void startStream();
    void stopStream();
    void unlock();
    void sleep();
    QLabel *m_view;
    QPushButton *m_btnStart;
    QPushButton *m_btnStop;
    RtmpPusher *m_pusher;
    RtmpPuller *m_puller;
    SensorWatcher *m_sensor;
    FaceReco *m_reco;
    CloudMsgClient *m_cloud;
    enum State { Sleeping, AwakeIdle, Streaming } m_state;
    QImage m_last;
    PowerManager *m_pm;
};
#endif
