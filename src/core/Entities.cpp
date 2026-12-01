#include "core/Entities.h"

#include <QDateTime>
#include <QUuid>
#include <stdexcept>

qint64 nowMs()
{
    return QDateTime::currentMSecsSinceEpoch();
}

QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

namespace {

void requireId(const QJsonObject &json, const char *kind)
{
    if (json.value(QStringLiteral("id")).toString().isEmpty())
        throw std::runtime_error(std::string(kind) + " json: \"id\" is required");
}

} // namespace

QJsonObject Zone::toJson() const
{
    QJsonObject o;
    o[QStringLiteral("id")] = id;
    o[QStringLiteral("title")] = title;
    o[QStringLiteral("x")] = x;
    o[QStringLiteral("y")] = y;
    o[QStringLiteral("w")] = w;
    o[QStringLiteral("h")] = h;
    o[QStringLiteral("color")] = color;
    o[QStringLiteral("sort")] = sort;
    o[QStringLiteral("updated_at")] = static_cast<double>(updatedAt);
    o[QStringLiteral("deleted")] = deleted;
    return o;
}

Zone Zone::fromJson(const QJsonObject &json)
{
    requireId(json, "zone");

    Zone z;
    z.id = json.value(QStringLiteral("id")).toString();
    z.title = json.value(QStringLiteral("title")).toString();
    z.x = json.value(QStringLiteral("x")).toDouble(0.0);
    z.y = json.value(QStringLiteral("y")).toDouble(0.0);
    z.w = json.value(QStringLiteral("w")).toDouble(300.0);
    z.h = json.value(QStringLiteral("h")).toDouble(460.0);
    z.color = json.value(QStringLiteral("color")).toString(QStringLiteral("#4c8dff"));
    z.sort = json.value(QStringLiteral("sort")).toInt(0);
    z.updatedAt = static_cast<qint64>(json.value(QStringLiteral("updated_at")).toDouble(0.0));
    z.deleted = json.value(QStringLiteral("deleted")).toBool(false);
    return z;
}

QJsonObject Card::toJson() const
{
    QJsonObject o;
    o[QStringLiteral("id")] = id;
    o[QStringLiteral("zone_id")] = zoneId;
    o[QStringLiteral("title")] = title;
    o[QStringLiteral("notes")] = notes;
    o[QStringLiteral("sort")] = sort;
    o[QStringLiteral("created_at")] = static_cast<double>(createdAt);
    o[QStringLiteral("updated_at")] = static_cast<double>(updatedAt);
    o[QStringLiteral("deleted")] = deleted;
    return o;
}

Card Card::fromJson(const QJsonObject &json)
{
    requireId(json, "card");

    Card c;
    c.id = json.value(QStringLiteral("id")).toString();
    c.zoneId = json.value(QStringLiteral("zone_id")).toString();
    c.title = json.value(QStringLiteral("title")).toString();
    c.notes = json.value(QStringLiteral("notes")).toString();
    c.sort = json.value(QStringLiteral("sort")).toInt(0);
    c.createdAt = static_cast<qint64>(json.value(QStringLiteral("created_at")).toDouble(0.0));
    c.updatedAt = static_cast<qint64>(json.value(QStringLiteral("updated_at")).toDouble(0.0));
    if (c.updatedAt == 0)
        c.updatedAt = c.createdAt;
    c.deleted = json.value(QStringLiteral("deleted")).toBool(false);
    return c;
}
