#include "core/Store.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <stdexcept>

namespace {

[[noreturn]] void fail(const QString &what, const QSqlError &error)
{
    throw std::runtime_error(QStringLiteral("%1: %2").arg(what, error.text()).toStdString());
}

QVariant boolValue(bool v)
{
    return v ? 1 : 0;
}

QVariant textValue(const QString &value)
{
    return QVariant(value.isNull() ? QString::fromLatin1("") : value);
}

Zone readZone(const QSqlQuery &q)
{
    Zone z;
    z.id = q.value(0).toString();
    z.title = q.value(1).toString();
    z.x = q.value(2).toDouble();
    z.y = q.value(3).toDouble();
    z.w = q.value(4).toDouble();
    z.h = q.value(5).toDouble();
    z.color = q.value(6).toString();
    z.sort = q.value(7).toInt();
    z.updatedAt = q.value(8).toLongLong();
    z.deleted = q.value(9).toInt() != 0;
    z.dirty = q.value(10).toInt() != 0;
    z.seq = q.value(11).toLongLong();
    return z;
}

Card readCard(const QSqlQuery &q)
{
    Card c;
    c.id = q.value(0).toString();
    c.zoneId = q.value(1).toString();
    c.title = q.value(2).toString();
    c.notes = q.value(3).toString();
    c.sort = q.value(4).toInt();
    c.createdAt = q.value(5).toLongLong();
    c.updatedAt = q.value(6).toLongLong();
    c.deleted = q.value(7).toInt() != 0;
    c.dirty = q.value(8).toInt() != 0;
    c.seq = q.value(9).toLongLong();
    return c;
}

const char *kZoneColumns = "id, title, x, y, w, h, color, sort, updated_at, deleted, dirty, seq";
const char *kCardColumns = "id, zone_id, title, notes, sort, created_at, updated_at, deleted, dirty, seq";

} // namespace

Store::Store(QString path)
    : m_path(std::move(path))
    , m_connection(QStringLiteral("flowboard_%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces)))
{
}

Store::~Store()
{
    m_db.close();
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connection);
}

void Store::open()
{
    const QFileInfo info(m_path);
    if (!QDir().mkpath(info.absolutePath()))
        throw std::runtime_error(QStringLiteral("cannot create directory %1").arg(info.absolutePath()).toStdString());

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connection);
    m_db.setDatabaseName(m_path);
    if (!m_db.open())
        fail(QStringLiteral("open %1").arg(m_path), m_db.lastError());

    exec(QStringLiteral("PRAGMA journal_mode=WAL"));
    exec(QStringLiteral("PRAGMA synchronous=NORMAL"));
    exec(QStringLiteral("PRAGMA busy_timeout=5000"));
    exec(QStringLiteral("PRAGMA foreign_keys=OFF"));

    exec(QStringLiteral(R"(CREATE TABLE IF NOT EXISTS meta(
            key TEXT PRIMARY KEY,
            value TEXT NOT NULL
        ))"));
    exec(QStringLiteral(R"(CREATE TABLE IF NOT EXISTS zones(
            id TEXT PRIMARY KEY,
            title TEXT NOT NULL DEFAULT '',
            x REAL NOT NULL DEFAULT 0,
            y REAL NOT NULL DEFAULT 0,
            w REAL NOT NULL DEFAULT 300,
            h REAL NOT NULL DEFAULT 460,
            color TEXT NOT NULL DEFAULT '#4c8dff',
            sort INTEGER NOT NULL DEFAULT 0,
            updated_at INTEGER NOT NULL DEFAULT 0,
            deleted INTEGER NOT NULL DEFAULT 0,
            dirty INTEGER NOT NULL DEFAULT 0,
            seq INTEGER NOT NULL DEFAULT 0
        ))"));
    exec(QStringLiteral(R"(CREATE TABLE IF NOT EXISTS cards(
            id TEXT PRIMARY KEY,
            zone_id TEXT NOT NULL DEFAULT '',
            title TEXT NOT NULL DEFAULT '',
            notes TEXT NOT NULL DEFAULT '',
            sort INTEGER NOT NULL DEFAULT 0,
            created_at INTEGER NOT NULL DEFAULT 0,
            updated_at INTEGER NOT NULL DEFAULT 0,
            deleted INTEGER NOT NULL DEFAULT 0,
            dirty INTEGER NOT NULL DEFAULT 0,
            seq INTEGER NOT NULL DEFAULT 0
        ))"));
    exec(QStringLiteral("CREATE INDEX IF NOT EXISTS cards_zone_idx ON cards(zone_id, sort)"));
    exec(QStringLiteral("CREATE INDEX IF NOT EXISTS cards_seq_idx ON cards(seq)"));
    exec(QStringLiteral("CREATE INDEX IF NOT EXISTS zones_seq_idx ON zones(seq)"));
}

void Store::exec(const QString &sql)
{
    QSqlQuery q(m_db);
    if (!q.exec(sql))
        fail(sql, q.lastError());
}

QVector<Zone> Store::zones(bool includeDeleted) const
{
    QSqlQuery q(m_db);
    const QString sql = QStringLiteral("SELECT %1 FROM zones %2 ORDER BY sort, updated_at")
                            .arg(QLatin1String(kZoneColumns),
                                 includeDeleted ? QString() : QStringLiteral("WHERE deleted = 0"));
    if (!q.exec(sql))
        fail(sql, q.lastError());

    QVector<Zone> out;
    while (q.next())
        out.append(readZone(q));
    return out;
}

QVector<Card> Store::cards(bool includeDeleted) const
{
    QSqlQuery q(m_db);
    const QString sql = QStringLiteral("SELECT %1 FROM cards %2 ORDER BY zone_id, sort, created_at")
                            .arg(QLatin1String(kCardColumns),
                                 includeDeleted ? QString() : QStringLiteral("WHERE deleted = 0"));
    if (!q.exec(sql))
        fail(sql, q.lastError());

    QVector<Card> out;
    while (q.next())
        out.append(readCard(q));
    return out;
}

QVector<Zone> Store::zonesSince(qint64 seq) const
{
    QSqlQuery q(m_db);
    const QString sql = QStringLiteral("SELECT %1 FROM zones WHERE seq > ? ORDER BY seq")
                            .arg(QLatin1String(kZoneColumns));
    q.prepare(sql);
    q.addBindValue(seq);
    if (!q.exec())
        fail(sql, q.lastError());

    QVector<Zone> out;
    while (q.next())
        out.append(readZone(q));
    return out;
}

QVector<Card> Store::cardsSince(qint64 seq) const
{
    QSqlQuery q(m_db);
    const QString sql = QStringLiteral("SELECT %1 FROM cards WHERE seq > ? ORDER BY seq")
                            .arg(QLatin1String(kCardColumns));
    q.prepare(sql);
    q.addBindValue(seq);
    if (!q.exec())
        fail(sql, q.lastError());

    QVector<Card> out;
    while (q.next())
        out.append(readCard(q));
    return out;
}

QVector<Zone> Store::dirtyZones() const
{
    QSqlQuery q(m_db);
    const QString sql = QStringLiteral("SELECT %1 FROM zones WHERE dirty = 1 ORDER BY seq")
                            .arg(QLatin1String(kZoneColumns));
    if (!q.exec(sql))
        fail(sql, q.lastError());

    QVector<Zone> out;
    while (q.next())
        out.append(readZone(q));
    return out;
}

QVector<Card> Store::dirtyCards() const
{
    QSqlQuery q(m_db);
    const QString sql = QStringLiteral("SELECT %1 FROM cards WHERE dirty = 1 ORDER BY seq")
                            .arg(QLatin1String(kCardColumns));
    if (!q.exec(sql))
        fail(sql, q.lastError());

    QVector<Card> out;
    while (q.next())
        out.append(readCard(q));
    return out;
}

Zone Store::zone(const QString &id) const
{
    QSqlQuery q(m_db);
    const QString sql = QStringLiteral("SELECT %1 FROM zones WHERE id = ?").arg(QLatin1String(kZoneColumns));
    q.prepare(sql);
    q.addBindValue(id);
    if (!q.exec())
        fail(sql, q.lastError());
    if (!q.next())
        throw std::runtime_error(QStringLiteral("zone %1 not found").arg(id).toStdString());
    return readZone(q);
}

Card Store::card(const QString &id) const
{
    QSqlQuery q(m_db);
    const QString sql = QStringLiteral("SELECT %1 FROM cards WHERE id = ?").arg(QLatin1String(kCardColumns));
    q.prepare(sql);
    q.addBindValue(id);
    if (!q.exec())
        fail(sql, q.lastError());
    if (!q.next())
        throw std::runtime_error(QStringLiteral("card %1 not found").arg(id).toStdString());
    return readCard(q);
}

void Store::saveZone(Zone zone)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"(INSERT INTO zones(id, title, x, y, w, h, color, sort, updated_at, deleted, dirty, seq)
            VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
            ON CONFLICT(id) DO UPDATE SET
                title = excluded.title,
                x = excluded.x,
                y = excluded.y,
                w = excluded.w,
                h = excluded.h,
                color = excluded.color,
                sort = excluded.sort,
                updated_at = excluded.updated_at,
                deleted = excluded.deleted,
                dirty = excluded.dirty,
                seq = excluded.seq)"));
    q.addBindValue(zone.id);
    q.addBindValue(textValue(zone.title));
    q.addBindValue(zone.x);
    q.addBindValue(zone.y);
    q.addBindValue(zone.w);
    q.addBindValue(zone.h);
    q.addBindValue(textValue(zone.color));
    q.addBindValue(zone.sort);
    q.addBindValue(zone.updatedAt);
    q.addBindValue(boolValue(zone.deleted));
    q.addBindValue(boolValue(zone.dirty));
    q.addBindValue(zone.seq);
    if (!q.exec())
        fail(QStringLiteral("save zone %1").arg(zone.id), q.lastError());
}

void Store::saveCard(Card card)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"(INSERT INTO cards(id, zone_id, title, notes, sort, created_at, updated_at, deleted, dirty, seq)
            VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
            ON CONFLICT(id) DO UPDATE SET
                zone_id = excluded.zone_id,
                title = excluded.title,
                notes = excluded.notes,
                sort = excluded.sort,
                created_at = excluded.created_at,
                updated_at = excluded.updated_at,
                deleted = excluded.deleted,
                dirty = excluded.dirty,
                seq = excluded.seq)"));
    q.addBindValue(card.id);
    q.addBindValue(textValue(card.zoneId));
    q.addBindValue(textValue(card.title));
    q.addBindValue(textValue(card.notes));
    q.addBindValue(card.sort);
    q.addBindValue(card.createdAt);
    q.addBindValue(card.updatedAt);
    q.addBindValue(boolValue(card.deleted));
    q.addBindValue(boolValue(card.dirty));
    q.addBindValue(card.seq);
    if (!q.exec())
        fail(QStringLiteral("save card %1").arg(card.id), q.lastError());
}

bool Store::applyRemoteZone(Zone zone, bool assignSeq)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT updated_at FROM zones WHERE id = ?"));
    q.addBindValue(zone.id);
    if (!q.exec())
        fail(QStringLiteral("select zone %1").arg(zone.id), q.lastError());

    if (q.next() && q.value(0).toLongLong() > zone.updatedAt)
        return false;

    zone.dirty = false;
    if (assignSeq)
        zone.seq = allocateSeq();
    saveZone(zone);
    return true;
}

bool Store::applyRemoteCard(Card card, bool assignSeq)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT updated_at FROM cards WHERE id = ?"));
    q.addBindValue(card.id);
    if (!q.exec())
        fail(QStringLiteral("select card %1").arg(card.id), q.lastError());

    if (q.next() && q.value(0).toLongLong() > card.updatedAt)
        return false;

    card.dirty = false;
    if (assignSeq)
        card.seq = allocateSeq();
    saveCard(card);
    return true;
}

void Store::clearZoneDirtyIf(const QString &id, qint64 updatedAt)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE zones SET dirty = 0 WHERE id = ? AND updated_at = ?"));
    q.bindValue(0, id);
    q.bindValue(1, updatedAt);
    if (!q.exec())
        fail(QStringLiteral("clear dirty zone %1").arg(id), q.lastError());
}

void Store::clearCardDirtyIf(const QString &id, qint64 updatedAt)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE cards SET dirty = 0 WHERE id = ? AND updated_at = ?"));
    q.bindValue(0, id);
    q.bindValue(1, updatedAt);
    if (!q.exec())
        fail(QStringLiteral("clear dirty card %1").arg(id), q.lastError());
}

qint64 Store::allocateSeq()
{
    const qint64 next = meta(QStringLiteral("seq"), QStringLiteral("0")).toLongLong() + 1;
    setMeta(QStringLiteral("seq"), QString::number(next));
    return next;
}

QString Store::meta(const QString &key, const QString &fallback) const
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT value FROM meta WHERE key = ?"));
    q.addBindValue(key);
    if (!q.exec())
        fail(QStringLiteral("read meta %1").arg(key), q.lastError());
    if (!q.next())
        return fallback;
    return q.value(0).toString();
}

void Store::setMeta(const QString &key, const QString &value)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO meta(key, value) VALUES(?, ?) ON CONFLICT(key) DO UPDATE SET value = excluded.value"));
    q.addBindValue(key);
    q.addBindValue(value);
    if (!q.exec())
        fail(QStringLiteral("write meta %1").arg(key), q.lastError());
}

void Store::begin()
{
    if (!m_db.transaction())
        fail(QStringLiteral("begin transaction"), m_db.lastError());
}

void Store::commit()
{
    if (!m_db.commit())
        fail(QStringLiteral("commit transaction"), m_db.lastError());
}

void Store::rollback()
{
    m_db.rollback();
}
