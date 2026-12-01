#include "app/AppSettings.h"

#include <QCoreApplication>
#include <QProcess>
#include <QProcessEnvironment>

#include <algorithm>
#include <cmath>

namespace {
const char *kKeyScale = "ui/scale";
}

qreal AppSettings::clampScale(qreal scale)
{
    return std::clamp(scale, kMinScale, kMaxScale);
}

qreal AppSettings::storedScale()
{
    QSettings settings(QStringLiteral("flowboard"), QStringLiteral("flowboard"));
    return clampScale(settings.value(QLatin1String(kKeyScale), 1.0).toReal());
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_settings(QStringLiteral("flowboard"), QStringLiteral("flowboard"))
{
    m_scale = storedScale();
}

void AppSettings::setScale(qreal scale)
{
    const qreal value = clampScale(scale);
    if (std::abs(value - m_scale) < 0.001)
        return;

    m_scale = value;
    m_settings.setValue(QLatin1String(kKeyScale), m_scale);
    emit scaleChanged();
}

QProcessEnvironment AppSettings::environmentForRestart(const QProcessEnvironment &environment)
{
    QProcessEnvironment result = environment;
    const auto restore = [&result](const char *baseKey, const char *targetKey) {
        const QString base = result.value(QLatin1String(baseKey));
        if (base.isEmpty())
            result.remove(QLatin1String(targetKey));
        else
            result.insert(QLatin1String(targetKey), base);
        result.remove(QLatin1String(baseKey));
    };
    restore(kBaseScaleEnv, "QT_SCALE_FACTOR");
    restore(kBasePolicyEnv, "QT_SCALE_FACTOR_ROUNDING_POLICY");
    return result;
}

void AppSettings::restartApplication()
{
    QStringList args = QCoreApplication::arguments();
    if (!args.isEmpty())
        args.removeFirst();

    QProcess process;
    process.setProgram(QCoreApplication::applicationFilePath());
    process.setArguments(args);
    process.setProcessEnvironment(environmentForRestart(QProcessEnvironment::systemEnvironment()));
    process.startDetached();
    QCoreApplication::quit();
}
