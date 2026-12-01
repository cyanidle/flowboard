#include "app/AppSettings.h"

#include <algorithm>
#include <cmath>

namespace {
const char *kKeyScale = "ui/scale";
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_settings(QStringLiteral("flowboard"), QStringLiteral("flowboard"))
{
    const qreal stored = m_settings.value(QLatin1String(kKeyScale), 1.0).toReal();
    m_scale = std::clamp(stored, kMinScale, kMaxScale);
}

void AppSettings::setScale(qreal scale)
{
    const qreal clamped = std::clamp(scale, kMinScale, kMaxScale);
    if (std::abs(clamped - m_scale) < 0.001)
        return;

    m_scale = clamped;
    m_settings.setValue(QLatin1String(kKeyScale), m_scale);
    emit scaleChanged();
}
