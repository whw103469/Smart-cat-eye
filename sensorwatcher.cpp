#include "sensorwatcher.h"
#include <QFile>
#include <QByteArray>
SensorWatcher::SensorWatcher(QObject *parent) : QObject(parent), m_last(-1) {
    connect(&m_timer, &QTimer::timeout, this, &SensorWatcher::poll);
}
void SensorWatcher::setGpioPath(const QString &path) { m_path = path; }
void SensorWatcher::start() { m_timer.start(50); }
void SensorWatcher::stop() { m_timer.stop(); }
void SensorWatcher::poll() {
    if (m_path.isEmpty()) return;
    QFile f(m_path);
    if (!f.open(QIODevice::ReadOnly)) return;
    QByteArray b = f.readAll().trimmed();
    f.close();
    int v = (b == "1") ? 1 : 0;
    if (m_last != -1 && m_last == 0 && v == 1) emit personDetected();
    m_last = v;
}
