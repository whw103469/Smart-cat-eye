#ifndef POWERMANAGER_H
#define POWERMANAGER_H
#include <QObject>
#include <QString>
class PowerManager : public QObject {
    Q_OBJECT
public:
    explicit PowerManager(QObject *parent = nullptr);
    void enterLightSleep();
    void exitLightSleep();
private:
    QString findBacklight();
    void writeFile(const QString &path, const QByteArray &data);
    QString m_backlightPath;
    int m_savedBrightness;
    QString m_savedGovernor;
};
#endif
