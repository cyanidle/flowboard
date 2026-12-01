#pragma once

#include "core/Entities.h"

#include <QSqlDatabase>
#include <QStringList>
#include <QVector>

class Store
{
public:
    explicit Store(QString path);
    ~Store();

    Store(const Store &) = delete;
    Store &operator=(const Store &) = delete;

    void open();
    QString path() const { return m_path; }

    QVector<Zone> zones(bool includeDeleted = false) const;
    QVector<Card> cards(bool includeDeleted = false) const;
    QVector<Zone> zonesSince(qint64 seq) const;
    QVector<Card> cardsSince(qint64 seq) const;

    QVector<Zone> dirtyZones() const;
    QVector<Card> dirtyCards() const;

    Zone zone(const QString &id) const;
    Card card(const QString &id) const;

    void saveZone(Zone zone);
    void saveCard(Card card);

    bool applyRemoteZone(Zone zone, bool assignSeq = false);
    bool applyRemoteCard(Card card, bool assignSeq = false);

    void clearZoneDirtyIf(const QString &id, qint64 updatedAt);
    void clearCardDirtyIf(const QString &id, qint64 updatedAt);

    qint64 allocateSeq();

    QString meta(const QString &key, const QString &fallback = {}) const;
    void setMeta(const QString &key, const QString &value);

    void begin();
    void commit();
    void rollback();

private:
    void exec(const QString &sql);

    QString m_path;
    QString m_connection;
    QSqlDatabase m_db;
};
