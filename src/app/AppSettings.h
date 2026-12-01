#pragma once

#include <QObject>
#include <QSettings>

class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal scale READ scale WRITE setScale NOTIFY scaleChanged)

public:
    static constexpr qreal kMinScale = 0.6;
    static constexpr qreal kMaxScale = 2.0;

    explicit AppSettings(QObject *parent = nullptr);

    qreal scale() const { return m_scale; }
    void setScale(qreal scale);

signals:
    void scaleChanged();

private:
    QSettings m_settings;
    qreal m_scale = 1.0;
};
