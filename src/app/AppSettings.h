#pragma once

#include <QObject>
#include <QProcessEnvironment>
#include <QSettings>

class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal scale READ scale WRITE setScale NOTIFY scaleChanged)
    Q_PROPERTY(qreal minScale READ minScale CONSTANT)
    Q_PROPERTY(qreal maxScale READ maxScale CONSTANT)

public:
    static constexpr qreal kMinScale = 0.6;
    static constexpr qreal kMaxScale = 2.0;
    static constexpr const char *kBaseScaleEnv = "FLOWBOARD_BASE_SCALE";
    static constexpr const char *kBasePolicyEnv = "FLOWBOARD_BASE_SCALE_POLICY";

    static qreal storedScale();
    static qreal clampScale(qreal scale);
    static QProcessEnvironment environmentForRestart(const QProcessEnvironment &environment);

    explicit AppSettings(QObject *parent = nullptr);

    qreal scale() const { return m_scale; }
    void setScale(qreal scale);

    qreal minScale() const { return kMinScale; }
    qreal maxScale() const { return kMaxScale; }

    Q_INVOKABLE void restartApplication();

signals:
    void scaleChanged();

private:
    QSettings m_settings;
    qreal m_scale = 1.0;
};
