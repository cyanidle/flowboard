#include "core/ZoneModel.h"

ZoneModel::ZoneModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ZoneModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_zones.size();
}

QVariant ZoneModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_zones.size())
        return {};

    const Zone &z = m_zones.at(index.row());
    switch (role) {
    case ZoneIdRole:
        return z.id;
    case TitleRole:
        return z.title;
    case XRole:
        return z.x;
    case YRole:
        return z.y;
    case WRole:
        return z.w;
    case HRole:
        return z.h;
    case ColorRole:
        return z.color;
    case SortRole:
        return z.sort;
    case CardCountRole:
        return m_counts.value(z.id, 0);
    default:
        return {};
    }
}

QHash<int, QByteArray> ZoneModel::roleNames() const
{
    return {
        {ZoneIdRole, "zoneId"},
        {TitleRole, "title"},
        {XRole, "zoneX"},
        {YRole, "zoneY"},
        {WRole, "zoneW"},
        {HRole, "zoneH"},
        {ColorRole, "color"},
        {SortRole, "sort"},
        {CardCountRole, "cardCount"},
    };
}

void ZoneModel::reset(QVector<Zone> zones, const QHash<QString, int> &cardCounts)
{
    const int previousCount = m_zones.size();
    beginResetModel();
    m_zones = std::move(zones);
    m_counts = cardCounts;
    endResetModel();

    if (previousCount != m_zones.size())
        emit countChanged();
}

QVariantMap ZoneModel::get(int row) const
{
    QVariantMap map;
    if (row < 0 || row >= m_zones.size())
        return map;

    const QModelIndex idx = index(row, 0);
    const auto roles = roleNames();
    for (auto it = roles.cbegin(); it != roles.cend(); ++it)
        map.insert(QString::fromUtf8(it.value()), data(idx, it.key()));
    return map;
}
