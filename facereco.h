#ifndef FACERECO_H
#define FACERECO_H
#include <QObject>
#include <QImage>
class FaceReco : public QObject {
    Q_OBJECT
public:
    enum Result { None, Known, Unknown };
    Q_ENUM(Result)
    explicit FaceReco(QObject *parent = nullptr);
    void setEnabled(bool on);
    bool enabled() const;
    Result recognize(const QImage &img);
private:
    bool m_enabled;
};
#endif
