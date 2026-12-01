#include "core/CardFilterModel.h"

#include "core/CardModel.h"

CardFilterModel::CardFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setSortRole(CardModel::SortRole);
}

void CardFilterModel::setCardModel(CardModel *model)
{
    if (m_cardModel == model)
        return;

    m_cardModel = model;
    setSourceModel(model);
    sort(0, Qt::AscendingOrder);
    emit cardModelChanged();
}

void CardFilterModel::setZoneId(const QString &zoneId)
{
    if (m_zoneId == zoneId)
        return;

    m_zoneId = zoneId;
    setFilterRole(CardModel::ZoneIdRole);
    setFilterFixedString(zoneId);
    invalidateFilter();
    emit zoneIdChanged();
}
