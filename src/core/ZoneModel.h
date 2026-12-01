#pragma once

#include "core/Entities.h"

#include <QAbstractListModel>
#include <QHash>
#include <QVector>

class ZoneModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        ZoneIdRole = Qt::UserRole + 1,
        TitleRole,
        XRole,
        YRole,
        WRole,
        HRole,
        ColorRole,
        SortRole,
        CardCountRole,
    };

    explicit ZoneModel(QObject *parent = nullptr);

    int count() const { return m_zones.size(); }
    Q_INVOKABLE QVariantMap get(int row) const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void reset(QVector<Zone> zones, const QHash<QString, int> &cardCounts);

signals:
    void countChanged();

private:
    QVector<Zone> m_zones;
    QHash<QString, int> m_counts;
};
