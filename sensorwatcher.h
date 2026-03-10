#ifndef SENSORWATCHER_H
#define SENSORWATCHER_H
#include <QObject>
#include <QTimer>
#include <QString>
class SensorWatcher : public QObject {
    Q_OBJECT
public:
    explicit SensorWatcher(QObject *parent = nullptr);
    void setGpioPath(const QString &path);
    void start();
    void stop();
signals:
    void personDetected();
private slots:
    void poll();
private:
    QTimer m_timer;
    QString m_path;
    int m_last;
};
#endif
