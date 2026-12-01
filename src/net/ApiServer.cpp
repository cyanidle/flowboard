#include "net/ApiServer.h"

#include "core/Store.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>
#include <stdexcept>

ApiServer::ApiServer(Store *store, QString token, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_token(std::move(token))
    , m_http(new HttpServer([this](const HttpRequest &request) { return handle(request); }, this))
{
}

bool ApiServer::listen(const QHostAddress &address, quint16 port, QString *error)
{
    return m_http->listen(address, port, error);
}

quint16 ApiServer::port() const
{
    return m_http->port();
}

bool ApiServer::authorized(const HttpRequest &request) const
{
    if (m_token.isEmpty())
        return true;
    return request.headers.value("x-flow-token") == m_token.toUtf8();
}

HttpResponse ApiServer::handle(const HttpRequest &request)
{
    if (!authorized(request))
        return HttpResponse::error(401, QStringLiteral("bad or missing X-Flow-Token"));

    const QUrl url(QStringLiteral("http://localhost") + request.target);
    const QString path = url.path();

    if (path == QLatin1String("/api/health")) {
        QJsonObject out;
        out[QStringLiteral("status")] = QStringLiteral("ok");
        out[QStringLiteral("name")] = QStringLiteral("flowboard");
        out[QStringLiteral("seq")] = static_cast<double>(m_store->meta(QStringLiteral("seq"), QStringLiteral("0")).toLongLong());
        return HttpResponse::json(QJsonDocument(out).toJson(QJsonDocument::Compact));
    }

    if (path == QLatin1String("/api/changes")) {
        if (request.method == QLatin1String("GET"))
            return changesGet(QUrlQuery(url.query()));
        if (request.method == QLatin1String("POST"))
            return changesPost(request.body);
        return HttpResponse::error(405, QStringLiteral("use GET or POST"));
    }

    return HttpResponse::error(404, QStringLiteral("no such endpoint: %1").arg(path));
}

HttpResponse ApiServer::changesGet(const QUrlQuery &query)
{
    const qint64 since = query.queryItemValue(QStringLiteral("since")).toLongLong();

    QJsonArray zones;
    for (const Zone &z : m_store->zonesSince(since))
        zones.append(z.toJson());

    QJsonArray cards;
    for (const Card &c : m_store->cardsSince(since))
        cards.append(c.toJson());

    QJsonObject out;
    out[QStringLiteral("seq")] = static_cast<double>(m_store->meta(QStringLiteral("seq"), QStringLiteral("0")).toLongLong());
    out[QStringLiteral("zones")] = zones;
    out[QStringLiteral("cards")] = cards;
    return HttpResponse::json(QJsonDocument(out).toJson(QJsonDocument::Compact));
}

HttpResponse ApiServer::changesPost(const QByteArray &body)
{
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError)
        return HttpResponse::error(400, QStringLiteral("bad json: %1").arg(parseError.errorString()));
    if (!doc.isObject())
        return HttpResponse::error(400, QStringLiteral("body must be a json object"));

    const QJsonObject in = doc.object();

    QJsonArray zones;
    QJsonArray cards;

    m_store->begin();
    try {
        for (const QJsonValue &value : in.value(QStringLiteral("zones")).toArray()) {
            Zone zone = Zone::fromJson(value.toObject());
            m_store->applyRemoteZone(zone, true);
            zones.append(m_store->zone(zone.id).toJson());
        }
        for (const QJsonValue &value : in.value(QStringLiteral("cards")).toArray()) {
            Card card = Card::fromJson(value.toObject());
            m_store->applyRemoteCard(card, true);
            cards.append(m_store->card(card.id).toJson());
        }
        m_store->commit();
    } catch (const std::exception &e) {
        m_store->rollback();
        return HttpResponse::error(400, QString::fromUtf8(e.what()));
    }

    QJsonObject out;
    out[QStringLiteral("seq")] = static_cast<double>(m_store->meta(QStringLiteral("seq"), QStringLiteral("0")).toLongLong());
    out[QStringLiteral("zones")] = zones;
    out[QStringLiteral("cards")] = cards;
    return HttpResponse::json(QJsonDocument(out).toJson(QJsonDocument::Compact));
}
