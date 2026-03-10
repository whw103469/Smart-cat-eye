#include "facereco.h"
FaceReco::FaceReco(QObject *parent) : QObject(parent), m_enabled(true) {}
void FaceReco::setEnabled(bool on) { m_enabled = on; }
bool FaceReco::enabled() const { return m_enabled; }
FaceReco::Result FaceReco::recognize(const QImage &img) {
    if (!m_enabled || img.isNull()) return None;
    return Unknown;
}
