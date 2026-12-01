#include "net/SyncClient.h"

#include "core/Store.h"

#include <QEventLoop>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QTime>
#include <QUrlQuery>
#include <stdexcept>

namespace {
constexpr int kRequestTimeoutMs = 8000;
constexpr int kAutoSyncIntervalMs = 15000;
const char *kKeyServerUrl = "sync/serverUrl";
const char *kKeyToken = "sync/token";
const char *kKeyEnabled = "sync/enabled";
const char *kMetaSeq = "server_seq";
} // namespace

SyncClient::SyncClient(Store *store, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_net(new QNetworkAccessManager(this))
{
    QSettings settings(QStringLiteral("flowboard"), QStringLiteral("flowboard"));
    m_serverUrl = settings.value(QLatin1String(kKeyServerUrl)).toString();
    m_token = settings.value(QLatin1String(kKeyToken)).toString();
    m_enabled = settings.value(QLatin1String(kKeyEnabled), false).toBool();
    m_seq = m_store->meta(QLatin1String(kMetaSeq), QStringLiteral("0")).toLongLong();

    m_autoTimer.setInterval(kAutoSyncIntervalMs);
    connect(&m_autoTimer, &QTimer::timeout, this, [this] {
        if (!m_busy)
            syncNow();
    });

    m_debounce.setSingleShot(true);
    connect(&m_debounce, &QTimer::timeout, this, [this] {
        if (!m_busy)
            syncNow();
    });

    updateAutoTimer();
    if (!m_enabled)
        setStatus(QStringLiteral("синхронизация выключена"));
    else if (m_serverUrl.isEmpty())
        setStatus(QStringLiteral("сервер не задан"));
    else
        setStatus(QStringLiteral("ожидание"));
}

void SyncClient::setPersistSettings(bool persist)
{
    m_persist = persist;
}

void SyncClient::setServerUrl(const QString &url)
{
    QString trimmed = url.trimmed();
    while (trimmed.endsWith(QLatin1Char('/')))
        trimmed.chop(1);
    if (m_serverUrl == trimmed)
        return;

    m_serverUrl = trimmed;
    if (m_persist)
        QSettings(QStringLiteral("flowboard"), QStringLiteral("flowboard")).setValue(QLatin1String(kKeyServerUrl), trimmed);
    if (!m_busy)
        setStatus(m_enabled ? QStringLiteral("ожидание") : QStringLiteral("синхронизация выключена"));
    updateAutoTimer();
    emit settingsChanged();
}

void SyncClient::setToken(const QString &token)
{
    if (m_token == token)
        return;

    m_token = token;
    if (m_persist)
        QSettings(QStringLiteral("flowboard"), QStringLiteral("flowboard")).setValue(QLatin1String(kKeyToken), token);
    emit settingsChanged();
}

void SyncClient::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;

    m_enabled = enabled;
    if (m_persist)
        QSettings(QStringLiteral("flowboard"), QStringLiteral("flowboard")).setValue(QLatin1String(kKeyEnabled), enabled);
    if (!m_busy)
        setStatus(enabled ? QStringLiteral("ожидание") : QStringLiteral("синхронизация выключена"));
    updateAutoTimer();
    emit settingsChanged();
}

void SyncClient::updateAutoTimer()
{
    if (m_enabled && !m_serverUrl.isEmpty())
        m_autoTimer.start();
    else
        m_autoTimer.stop();
}

void SyncClient::setStatus(const QString &status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}

QUrl SyncClient::changesUrl() const
{
    return QUrl(m_serverUrl + QStringLiteral("/api/changes"));
}

QNetworkRequest SyncClient::makeRequest(const QUrl &url) const
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(kRequestTimeoutMs);
    if (!m_token.isEmpty())
        request.setRawHeader("X-Flow-Token", m_token.toUtf8());
    return request;
}

void SyncClient::syncNow()
{
    if (m_busy)
        return;
    if (!m_enabled) {
        setStatus(QStringLiteral("синхронизация выключена"));
        emit finished(false);
        return;
    }
    if (m_serverUrl.isEmpty()) {
        setStatus(QStringLiteral("сервер не задан"));
        emit finished(false);
        return;
    }

    m_busy = true;
    m_debounce.stop();
    emit busyChanged();
    setStatus(QStringLiteral("синхронизация…"));
    m_seq = m_store->meta(QLatin1String(kMetaSeq), QStringLiteral("0")).toLongLong();
    requestPull();
}

void SyncClient::scheduleSync(int delayMs)
{
    if (!m_enabled || m_serverUrl.isEmpty() || m_busy)
        return;
    m_debounce.start(delayMs);
}

void SyncClient::requestPull()
{
    QUrl url = changesUrl();
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("since"), QString::number(m_seq));
    url.setQuery(query);

    QNetworkReply *reply = m_net->get(makeRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            finishSync(false, reply->errorString());
            return;
        }

        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            finishSync(false, QStringLiteral("ответ сервера не разобран: %1").arg(parseError.errorString()));
            return;
        }

        try {
            applyPayload(doc.object());
        } catch (const std::exception &e) {
            finishSync(false, QString::fromUtf8(e.what()));
            return;
        }

        requestPush();
    });
}

void SyncClient::requestPush()
{
    const QVector<Zone> zones = m_store->dirtyZones();
    const QVector<Card> cards = m_store->dirtyCards();

    m_pushingZones = zones;
    m_pushingCards = cards;

    if (zones.isEmpty() && cards.isEmpty()) {
        finishSync(true);
        return;
    }

    QJsonArray zoneArray;
    for (const Zone &z : zones)
        zoneArray.append(z.toJson());
    QJsonArray cardArray;
    for (const Card &c : cards)
        cardArray.append(c.toJson());

    QJsonObject body;
    body[QStringLiteral("zones")] = zoneArray;
    body[QStringLiteral("cards")] = cardArray;

    QNetworkReply *reply = m_net->post(makeRequest(changesUrl()), QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            finishSync(false, reply->errorString());
            return;
        }

        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            finishSync(false, QStringLiteral("ответ сервера не разобран: %1").arg(parseError.errorString()));
            return;
        }

        try {
            applyPayload(doc.object());
            for (const Zone &z : m_pushingZones)
                m_store->clearZoneDirtyIf(z.id, z.updatedAt);
            for (const Card &c : m_pushingCards)
                m_store->clearCardDirtyIf(c.id, c.updatedAt);
        } catch (const std::exception &e) {
            finishSync(false, QString::fromUtf8(e.what()));
            return;
        }

        finishSync(true);
    });
}

void SyncClient::applyPayload(const QJsonObject &payload)
{
    bool changed = false;

    m_store->begin();
    try {
        for (const QJsonValue &value : payload.value(QStringLiteral("zones")).toArray()) {
            if (m_store->applyRemoteZone(Zone::fromJson(value.toObject())))
                changed = true;
        }
        for (const QJsonValue &value : payload.value(QStringLiteral("cards")).toArray()) {
            if (m_store->applyRemoteCard(Card::fromJson(value.toObject())))
                changed = true;
        }
        m_store->commit();
    } catch (...) {
        m_store->rollback();
        throw;
    }

    const qint64 seq = static_cast<qint64>(payload.value(QStringLiteral("seq")).toDouble(m_seq));
    if (seq > m_seq) {
        m_seq = seq;
        m_store->setMeta(QLatin1String(kMetaSeq), QString::number(seq));
    }

    if (changed)
        emit boardChanged();
}

void SyncClient::finishSync(bool ok, const QString &error)
{
    m_busy = false;
    emit busyChanged();

    if (ok) {
        m_lastSync = QTime::currentTime().toString(QStringLiteral("HH:mm:ss"));
        setStatus(QStringLiteral("синхронизировано в %1").arg(m_lastSync));
    } else {
        setStatus(QStringLiteral("ошибка: %1").arg(error));
    }
    emit finished(ok);
}

bool SyncClient::syncBlocking(int timeoutMs)
{
    if (!m_enabled) {
        setStatus(QStringLiteral("синхронизация выключена (включите --sync или флаг sync/enabled)"));
        return false;
    }

    QEventLoop loop;
    bool ok = false;
    const auto connection = connect(this, &SyncClient::finished, this, [&loop, &ok](bool result) {
        ok = result;
        loop.quit();
    });
    QTimer guard;
    guard.setSingleShot(true);
    connect(&guard, &QTimer::timeout, &loop, &QEventLoop::quit);
    guard.start(timeoutMs);

    syncNow();
    if (m_busy)
        loop.exec();
    disconnect(connection);
    return ok;
}
