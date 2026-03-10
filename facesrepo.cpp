#include "facesrepo.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QByteArray>
#include <QDateTime>
FacesRepo::FacesRepo(QObject *parent) : QObject(parent) {}
bool FacesRepo::open(const QString &path) {
    if (QSqlDatabase::contains("faces")) m_db = QSqlDatabase::database("faces");
    else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", "faces");
        m_db.setDatabaseName(path);
    }
    return m_db.open();
}
bool FacesRepo::ensureSchema() {
    QSqlQuery q(m_db);
    q.exec("CREATE TABLE IF NOT EXISTS faces ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT,"
           "user_id VARCHAR(50) NOT NULL,"
           "user_name VARCHAR(100),"
           "feature_blob BLOB NOT NULL,"
           "confidence FLOAT,"
           "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
           "updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
           ");");
    q.exec("CREATE INDEX IF NOT EXISTS idx_faces_user_id ON faces(user_id);");
    q.exec("CREATE TABLE IF NOT EXISTS recognition_logs ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT,"
           "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,"
           "person_id VARCHAR(50),"
           "is_authorized BOOLEAN,"
           "action VARCHAR(50),"
           "image_path TEXT"
           ");");
    q.exec("CREATE INDEX IF NOT EXISTS idx_logs_timestamp ON recognition_logs(timestamp);");
    return true;
}
bool FacesRepo::updateFromJson(const QByteArray &json) {
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(json, &err);
    if (err.error != QJsonParseError::NoError || !doc.isArray()) return false;
    QSqlQuery find(m_db);
    QSqlQuery ins(m_db);
    QSqlQuery upd(m_db);
    find.prepare("SELECT id FROM faces WHERE user_id=?");
    ins.prepare("INSERT INTO faces(user_id,user_name,feature_blob,confidence,created_at,updated_at) VALUES(?,?,?,?,CURRENT_TIMESTAMP,CURRENT_TIMESTAMP)");
    upd.prepare("UPDATE faces SET user_name=?, feature_blob=?, confidence=?, updated_at=CURRENT_TIMESTAMP WHERE user_id=?");
    for (const QJsonValue &v : doc.array()) {
        QJsonObject o = v.toObject();
        QString user_id = o.value("user_id").toString();
        QString user_name = o.value("user_name").toString();
        QByteArray feature = QByteArray::fromBase64(o.value("feature_blob").toString().toUtf8());
        double conf = o.value("confidence").toDouble();
        find.bindValue(0, user_id);
        if (!find.exec()) continue;
        bool exists = false;
        if (find.next()) exists = true;
        if (!exists) {
            ins.bindValue(0, user_id);
            ins.bindValue(1, user_name);
            ins.bindValue(2, feature);
            ins.bindValue(3, conf);
            ins.exec();
        } else {
            upd.bindValue(0, user_name);
            upd.bindValue(1, feature);
            upd.bindValue(2, conf);
            upd.bindValue(3, user_id);
            upd.exec();
        }
    }
    return true;
}
bool FacesRepo::logRecognition(const QString &personId, bool authorized, const QString &action, const QString &imagePath) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO recognition_logs(timestamp, person_id, is_authorized, action, image_path) VALUES(?, ?, ?, ?, ?)");
    q.bindValue(0, QDateTime::currentDateTime().toString(Qt::ISODate));
    q.bindValue(1, personId);
    q.bindValue(2, authorized ? 1 : 0);
    q.bindValue(3, action);
    q.bindValue(4, imagePath);
    return q.exec();
}
