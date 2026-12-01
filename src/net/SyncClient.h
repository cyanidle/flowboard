#pragma once

#include "core/Entities.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVector>

class Store;
class QNetworkAccessManager;
class QNetworkRequest;

class SyncClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString serverUrl READ serverUrl WRITE setServerUrl NOTIFY settingsChanged)
    Q_PROPERTY(QString token READ token WRITE setToken NOTIFY settingsChanged)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString lastSync READ lastSync NOTIFY statusChanged)

public:
    explicit SyncClient(Store *store, QObject *parent = nullptr);

    void setPersistSettings(bool persist);

    QString serverUrl() const { return m_serverUrl; }
    void setServerUrl(const QString &url);
    QString token() const { return m_token; }
    void setToken(const QString &token);
    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    bool busy() const { return m_busy; }
    QString status() const { return m_status; }
    QString lastSync() const { return m_lastSync; }

    Q_INVOKABLE void syncNow();
    Q_INVOKABLE void scheduleSync(int delayMs = 1500);
    bool syncBlocking(int timeoutMs = 20000);

signals:
    void settingsChanged();
    void busyChanged();
    void statusChanged();
    void boardChanged();
    void finished(bool ok);

private:
    void requestPull();
    void requestPush();
    void applyPayload(const QJsonObject &payload);
    void finishSync(bool ok, const QString &error = {});
    void setStatus(const QString &status);
    void updateAutoTimer();
    QUrl changesUrl() const;
    QNetworkRequest makeRequest(const QUrl &url) const;

    Store *m_store;
    QNetworkAccessManager *m_net;
    QTimer m_autoTimer;
    QTimer m_debounce;
    QString m_serverUrl;
    QString m_token;
    QString m_status = QStringLiteral("синхронизация выключена");
    QString m_lastSync;
    bool m_enabled = false;
    bool m_busy = false;
    bool m_persist = true;
    qint64 m_seq = 0;
    QVector<Zone> m_pushingZones;
    QVector<Card> m_pushingCards;
};
