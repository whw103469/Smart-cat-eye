#ifndef CLOUDMSGCLIENT_H
#define CLOUDMSGCLIENT_H
#include <QObject>
#include <QByteArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>
class FacesRepo;
class CloudMsgClient : public QObject {
    Q_OBJECT
public:
    explicit CloudMsgClient(QObject *parent = nullptr);
    void start();
    void stop();
    void publishStranger();
    void publishUnlock();
    void handleIoTCommand(const QByteArray &payload);
    void requestSyncFaces();
signals:
    void remoteViewRequested();
    void remoteExitRequested();
    void facesUpdated();
private slots:
    void onPullFinished();
private:
    QNetworkAccessManager m_nam;
    FacesRepo *m_repo;
};
#endif
