#pragma once

#include "core/CardModel.h"
#include "core/Store.h"
#include "core/ZoneModel.h"

#include <QObject>
#include <QVariantMap>

class Board : public QObject
{
    Q_OBJECT
    Q_PROPERTY(ZoneModel *zones READ zones CONSTANT)
    Q_PROPERTY(CardModel *cards READ cards CONSTANT)
    Q_PROPERTY(int gridStep READ gridStep CONSTANT)

public:
    static constexpr int kGridStep = 20;

    explicit Board(QString dbPath, bool seedDefaults = true, QObject *parent = nullptr);

    ZoneModel *zones() const { return m_zones; }
    CardModel *cards() const { return m_cards; }
    int gridStep() const { return kGridStep; }

    Store *store() { return &m_store; }

    void reload();

    Q_INVOKABLE QString addCard(const QString &zoneId, const QString &title);
    Q_INVOKABLE bool updateCard(const QString &cardId, const QString &title, const QString &notes);
    Q_INVOKABLE bool deleteCard(const QString &cardId);
    Q_INVOKABLE bool moveCard(const QString &cardId, const QString &zoneId, int index);
    Q_INVOKABLE QVariantMap cardData(const QString &cardId) const;

    Q_INVOKABLE QString addZone(const QString &title);
    Q_INVOKABLE QString addZoneAt(const QString &title, double x, double y);
    Q_INVOKABLE bool updateZone(const QString &zoneId, const QString &title, const QString &color);
    Q_INVOKABLE bool setZoneGeometry(const QString &zoneId, double x, double y, double w, double h);
    Q_INVOKABLE bool deleteZone(const QString &zoneId);
    Q_INVOKABLE QVariantMap zoneData(const QString &zoneId) const;

    Q_INVOKABLE QString defaultZoneId() const;

signals:
    void errorOccurred(const QString &message);
    void changed();

private:
    qint64 stamp();
    void seedDefaultsForEmptyBoard(const QVector<Zone> &existing);
    void saveCard(Card card, bool markDirty);

    Store m_store;
    ZoneModel *m_zones = nullptr;
    CardModel *m_cards = nullptr;
    qint64 m_stamp = 0;
    int m_defaultSort = 0;
};
