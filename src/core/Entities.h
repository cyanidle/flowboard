#pragma once

#include <QJsonObject>
#include <QString>

qint64 nowMs();
QString newId();

struct Zone {
    QString id;
    QString title;
    double x = 0.0;
    double y = 0.0;
    double w = 300.0;
    double h = 460.0;
    QString color = QStringLiteral("#4c8dff");
    int sort = 0;
    qint64 updatedAt = 0;
    bool deleted = false;
    bool dirty = false;
    qint64 seq = 0;

    QJsonObject toJson() const;
    static Zone fromJson(const QJsonObject &json);
};

struct Card {
    QString id;
    QString zoneId;
    QString title;
    QString notes;
    int sort = 0;
    qint64 createdAt = 0;
    qint64 updatedAt = 0;
    bool deleted = false;
    bool dirty = false;
    qint64 seq = 0;

    QJsonObject toJson() const;
    static Card fromJson(const QJsonObject &json);
};
