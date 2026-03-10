#include "powermanager.h"
#include <QDir>
#include <QFile>
#include <QTextStream>
PowerManager::PowerManager(QObject *parent) : QObject(parent), m_savedBrightness(-1) {}
QString PowerManager::findBacklight() {
    if (!m_backlightPath.isEmpty()) return m_backlightPath;
    QDir d("/sys/class/backlight");
    QStringList entries = d.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (!entries.isEmpty()) {
        m_backlightPath = d.absoluteFilePath(entries.first());
    }
    return m_backlightPath;
}
void PowerManager::writeFile(const QString &path, const QByteArray &data) {
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(data);
        f.close();
    }
}
void PowerManager::enterLightSleep() {
    QString bl = findBacklight();
    if (!bl.isEmpty()) {
        QFile bf(bl + "/brightness");
        QFile bmax(bl + "/max_brightness");
        if (bf.open(QIODevice::ReadOnly)) {
            QByteArray cur = bf.readAll(); bf.close();
            m_savedBrightness = cur.trimmed().toInt();
        }
        writeFile(bl + "/brightness", QByteArray::number(0));
    }
    QFile gov("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor");
    if (gov.open(QIODevice::ReadOnly)) {
        QByteArray g = gov.readAll(); gov.close();
        m_savedGovernor = QString::fromUtf8(g.trimmed());
    }
    writeFile("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", QByteArray("powersave"));
    writeFile("/sys/class/graphics/fb0/blank", QByteArray("1"));
}
void PowerManager::exitLightSleep() {
    QString bl = findBacklight();
    if (!bl.isEmpty()) {
        if (m_savedBrightness > 0) writeFile(bl + "/brightness", QByteArray::number(m_savedBrightness));
        else writeFile(bl + "/brightness", QByteArray::number(1));
    }
    if (!m_savedGovernor.isEmpty())
        writeFile("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", m_savedGovernor.toUtf8());
    writeFile("/sys/class/graphics/fb0/blank", QByteArray("0"));
}
