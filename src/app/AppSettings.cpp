#include "app/AppSettings.h"

#include <QCoreApplication>
#include <QProcess>

#include <algorithm>
#include <cmath>

namespace {
const char *kKeyScale = "ui/scale";

qreal clamped(qreal scale)
{
    return std::clamp(scale, AppSettings::kMinScale, AppSettings::kMaxScale);
}
}

qreal AppSettings::storedScale()
{
    QSettings settings(QStringLiteral("flowboard"), QStringLiteral("flowboard"));
    return clamped(settings.value(QLatin1String(kKeyScale), 1.0).toReal());
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_settings(QStringLiteral("flowboard"), QStringLiteral("flowboard"))
{
    m_scale = storedScale();
}

void AppSettings::setScale(qreal scale)
{
    const qreal value = clamped(scale);
    if (std::abs(value - m_scale) < 0.001)
        return;

    m_scale = value;
    m_settings.setValue(QLatin1String(kKeyScale), m_scale);
    emit scaleChanged();
}

void AppSettings::restartApplication()
{
    QStringList args = QCoreApplication::arguments();
    if (!args.isEmpty())
        args.removeFirst();

    QProcess::startDetached(QCoreApplication::applicationFilePath(), args);
    QCoreApplication::quit();
}
