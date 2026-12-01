#include "core/Board.h"

#include "core/CardModel.h"
#include "core/ZoneModel.h"

#include <QDebug>
#include <QHash>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {

QStringList kDefaultZones = {
    QStringLiteral("Сейчас"),
    QStringLiteral("В работе"),
    QStringLiteral("Ждёт"),
    QStringLiteral("Готово"),
};

QStringList kPalette = {
    QStringLiteral("#4c8dff"),
    QStringLiteral("#f2a03d"),
    QStringLiteral("#9b6cff"),
    QStringLiteral("#3ecf8e"),
    QStringLiteral("#ff6b81"),
    QStringLiteral("#4ec9d9"),
};

constexpr double kDefaultZoneWidth = 280.0;
constexpr double kDefaultZoneHeight = 460.0;
constexpr double kZoneGap = 20.0;
constexpr double kBoardMargin = 20.0;

double snapToGrid(double value)
{
    return std::round(value / Board::kGridStep) * Board::kGridStep;
}

} // namespace

Board::Board(QString dbPath, bool seedDefaults, QObject *parent)
    : QObject(parent)
    , m_store(std::move(dbPath))
    , m_zones(new ZoneModel(this))
    , m_cards(new CardModel(this))
{
    try {
        m_store.open();
    } catch (const std::exception &e) {
        throw std::runtime_error(std::string("cannot open board storage: ") + e.what());
    }
    if (seedDefaults)
        seedDefaultsForEmptyBoard(m_store.zones());
    reload();
}

qint64 Board::stamp()
{
    const qint64 now = nowMs();
    m_stamp = std::max(now, m_stamp + 1);
    return m_stamp;
}

void Board::reload()
{
    const QVector<Zone> zones = m_store.zones();
    const QVector<Card> cards = m_store.cards();

    QHash<QString, int> counts;
    for (const Card &c : cards)
        counts[c.zoneId] += 1;

    m_defaultSort = 0;
    for (const Zone &z : zones)
        m_defaultSort = std::max(m_defaultSort, z.sort + 1);

    m_zones->reset(zones, counts);
    m_cards->reset(cards);
}

void Board::seedDefaultsForEmptyBoard(const QVector<Zone> &existing)
{
    if (!existing.isEmpty())
        return;

    const qint64 ts = stamp();
    for (int i = 0; i < kDefaultZones.size(); ++i) {
        Zone z;
        z.id = newId();
        z.title = kDefaultZones.at(i);
        z.x = kBoardMargin + i * (kDefaultZoneWidth + kZoneGap);
        z.y = kBoardMargin;
        z.w = kDefaultZoneWidth;
        z.h = kDefaultZoneHeight;
        z.color = kPalette.at(i % kPalette.size());
        z.sort = i;
        z.updatedAt = ts;
        z.seq = m_store.allocateSeq();
        z.dirty = true;
        m_store.saveZone(z);
    }
}

void Board::saveCard(Card card, bool markDirty)
{
    card.updatedAt = stamp();
    card.seq = m_store.allocateSeq();
    card.dirty = markDirty;
    m_store.saveCard(card);
}

QString Board::addCard(const QString &zoneId, const QString &title)
{
    try {
        const Zone zone = m_store.zone(zoneId);
        if (zone.deleted)
            throw std::runtime_error("zone is deleted");

        int nextSort = 0;
        for (const Card &c : m_store.cards()) {
            if (c.zoneId == zoneId)
                nextSort = std::max(nextSort, c.sort + 1);
        }

        Card card;
        card.id = newId();
        card.zoneId = zoneId;
        card.title = title;
        card.sort = nextSort;
        card.createdAt = stamp();
        saveCard(card, true);

        reload();
        emit changed();
        return card.id;
    } catch (const std::exception &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return {};
    }
}

bool Board::updateCard(const QString &cardId, const QString &title, const QString &notes)
{
    try {
        Card card = m_store.card(cardId);
        if (card.title == title && card.notes == notes)
            return true;
        card.title = title;
        card.notes = notes;
        saveCard(card, true);
        reload();
        emit changed();
        return true;
    } catch (const std::exception &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return false;
    }
}

bool Board::deleteCard(const QString &cardId)
{
    try {
        Card card = m_store.card(cardId);
        card.deleted = true;
        saveCard(card, true);
        reload();
        emit changed();
        return true;
    } catch (const std::exception &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return false;
    }
}

bool Board::moveCard(const QString &cardId, const QString &zoneId, int index)
{
    try {
        Card moved = m_store.card(cardId);
        if (moved.deleted)
            return false;
        const Zone target = m_store.zone(zoneId);
        if (target.deleted)
            return false;

        QVector<Card> siblings;
        int originalIndex = -1;
        for (const Card &c : m_store.cards()) {
            if (c.zoneId != zoneId)
                continue;
            if (c.id == cardId)
                originalIndex = siblings.size();
            else
                siblings.append(c);
        }

        std::sort(siblings.begin(), siblings.end(), [](const Card &a, const Card &b) {
            return a.sort < b.sort;
        });

        if (moved.zoneId == zoneId && originalIndex >= 0 && originalIndex < index)
            --index;

        index = std::clamp(index, 0, static_cast<int>(siblings.size()));
        siblings.insert(index, moved);

        bool touched = false;
        m_store.begin();
        for (int i = 0; i < siblings.size(); ++i) {
            Card &c = siblings[i];
            if (c.id == cardId) {
                if (c.zoneId == zoneId && c.sort == i) {
                    touched = true;
                    continue;
                }
                c.zoneId = zoneId;
                c.sort = i;
                saveCard(c, true);
                touched = true;
            } else if (c.sort != i) {
                c.sort = i;
                saveCard(c, true);
                touched = true;
            }
        }
        m_store.commit();

        if (touched) {
            reload();
            emit changed();
        }
        return true;
    } catch (const std::exception &e) {
        try {
            m_store.rollback();
        } catch (...) {
        }
        emit errorOccurred(QString::fromUtf8(e.what()));
        return false;
    }
}

QVariantMap Board::cardData(const QString &cardId) const
{
    QVariantMap map;
    try {
        const Card c = m_store.card(cardId);
        map[QStringLiteral("id")] = c.id;
        map[QStringLiteral("zoneId")] = c.zoneId;
        map[QStringLiteral("title")] = c.title;
        map[QStringLiteral("notes")] = c.notes;
        map[QStringLiteral("createdAt")] = c.createdAt;
        map[QStringLiteral("updatedAt")] = c.updatedAt;
    } catch (const std::exception &e) {
        qWarning("cardData(%s): %s", qPrintable(cardId), e.what());
    }
    return map;
}

QString Board::addZone(const QString &title)
{
    double x = kBoardMargin;
    double y = kBoardMargin;
    try {
        const QVector<Zone> zones = m_store.zones();
        double maxRight = kBoardMargin;
        for (const Zone &z : zones)
            maxRight = std::max(maxRight, z.x + z.w);
        if (!zones.isEmpty()) {
            x = maxRight + kZoneGap;
            y = zones.first().y;
        }
    } catch (const std::exception &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return {};
    }
    return addZoneAt(title, x, y);
}

QString Board::addZoneAt(const QString &title, double x, double y)
{
    try {
        const QVector<Zone> zones = m_store.zones();

        Zone zone;
        zone.id = newId();
        zone.title = title;
        zone.x = std::max(0.0, snapToGrid(x));
        zone.y = std::max(0.0, snapToGrid(y));
        zone.w = kDefaultZoneWidth;
        zone.h = kDefaultZoneHeight;
        zone.color = kPalette.at(zones.size() % kPalette.size());
        zone.sort = m_defaultSort;
        zone.updatedAt = stamp();
        zone.seq = m_store.allocateSeq();
        zone.dirty = true;
        m_store.saveZone(zone);

        reload();
        emit changed();
        return zone.id;
    } catch (const std::exception &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return {};
    }
}

bool Board::updateZone(const QString &zoneId, const QString &title, const QString &color)
{
    try {
        Zone zone = m_store.zone(zoneId);
        if (zone.title == title && zone.color == color)
            return true;
        zone.title = title;
        zone.color = color;
        zone.updatedAt = stamp();
        zone.seq = m_store.allocateSeq();
        zone.dirty = true;
        m_store.saveZone(zone);
        reload();
        emit changed();
        return true;
    } catch (const std::exception &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return false;
    }
}

bool Board::setZoneGeometry(const QString &zoneId, double x, double y, double w, double h)
{
    try {
        Zone zone = m_store.zone(zoneId);
        const double nx = std::max(0.0, snapToGrid(x));
        const double ny = std::max(0.0, snapToGrid(y));
        const double nw = std::max<double>(Board::kGridStep, snapToGrid(w));
        const double nh = std::max<double>(Board::kGridStep, snapToGrid(h));
        if (zone.x == nx && zone.y == ny && zone.w == nw && zone.h == nh)
            return true;
        zone.x = nx;
        zone.y = ny;
        zone.w = nw;
        zone.h = nh;
        zone.updatedAt = stamp();
        zone.seq = m_store.allocateSeq();
        zone.dirty = true;
        m_store.saveZone(zone);
        reload();
        emit changed();
        return true;
    } catch (const std::exception &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return false;
    }
}

bool Board::deleteZone(const QString &zoneId)
{
    try {
        Zone zone = m_store.zone(zoneId);
        const qint64 ts = stamp();

        m_store.begin();
        zone.deleted = true;
        zone.updatedAt = ts;
        zone.seq = m_store.allocateSeq();
        zone.dirty = true;
        m_store.saveZone(zone);

        for (Card card : m_store.cards()) {
            if (card.zoneId != zoneId)
                continue;
            card.deleted = true;
            card.updatedAt = ts;
            card.seq = m_store.allocateSeq();
            card.dirty = true;
            m_store.saveCard(card);
        }
        m_store.commit();

        reload();
        emit changed();
        return true;
    } catch (const std::exception &e) {
        try {
            m_store.rollback();
        } catch (...) {
        }
        emit errorOccurred(QString::fromUtf8(e.what()));
        return false;
    }
}

QVariantMap Board::zoneData(const QString &zoneId) const
{
    QVariantMap map;
    try {
        const Zone z = m_store.zone(zoneId);
        map[QStringLiteral("id")] = z.id;
        map[QStringLiteral("title")] = z.title;
        map[QStringLiteral("color")] = z.color;
    } catch (const std::exception &e) {
        qWarning("zoneData(%s): %s", qPrintable(zoneId), e.what());
    }
    return map;
}

QString Board::defaultZoneId() const
{
    const QVector<Zone> zones = m_store.zones();
    if (zones.isEmpty())
        return {};
    return zones.first().id;
}
