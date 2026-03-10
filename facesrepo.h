#ifndef FACESREPO_H
#define FACESREPO_H
#include <QObject>
#include <QByteArray>
#include <QSqlDatabase>
class FacesRepo : public QObject {
    Q_OBJECT
public:
    explicit FacesRepo(QObject *parent = nullptr);
    bool open(const QString &path = QStringLiteral("/root/faces.db"));
    bool ensureSchema();
    bool updateFromJson(const QByteArray &json);
    bool logRecognition(const QString &personId, bool authorized, const QString &action, const QString &imagePath);
private:
    QSqlDatabase m_db;
};
#endif
