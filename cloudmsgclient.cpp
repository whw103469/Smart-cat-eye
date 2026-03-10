#include "cloudmsgclient.h"
#include "facesrepo.h"
#include "config.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrl>
#include <QDebug>
CloudMsgClient::CloudMsgClient(QObject *parent) : QObject(parent), m_repo(new FacesRepo(this)) {
    m_repo->open();
    m_repo->ensureSchema();
}
void CloudMsgClient::start() {
    // 占位：在此处初始化与阿里云IoT平台的MQTT连接（计算用户名/密码/ClientId）
    // 收到透传指令后调用 handleIoTCommand(payload)
}
void CloudMsgClient::stop() {}
void CloudMsgClient::publishStranger() {
    // 占位：发布事件到阿里云IoT（TSL事件 或 自定义Topic）
}
void CloudMsgClient::publishUnlock() {
    // 占位：发布事件到阿里云IoT（TSL事件）
}
void CloudMsgClient::handleIoTCommand(const QByteArray &payload) {
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return;
    QJsonObject o = doc.object();
    const QString type = o.value("type").toString();
    if (type == QStringLiteral("remote_view_start")) emit remoteViewRequested();
    else if (type == QStringLiteral("remote_view_stop")) emit remoteExitRequested();
    else if (type == QStringLiteral("update_faces")) requestSyncFaces();
}
void CloudMsgClient::requestSyncFaces() {
    QNetworkRequest req(QUrl(QStringLiteral(FEATURES_PULL_URL)));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("MaoyanDevice/1.0"));
    QNetworkReply *rep = m_nam.get(req);
    connect(rep, &QNetworkReply::finished, this, &CloudMsgClient::onPullFinished);
}
void CloudMsgClient::onPullFinished() {
    auto *rep = qobject_cast<QNetworkReply*>(sender());
    if (!rep) return;
    if (rep->error() == QNetworkReply::NoError) {
        QByteArray body = rep->readAll();
        if (m_repo->updateFromJson(body)) emit facesUpdated();
    } else {
        qWarning() << "Pull faces failed:" << rep->errorString();
    }
    rep->deleteLater();
}
