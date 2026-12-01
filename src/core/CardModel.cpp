#include "core/CardModel.h"

CardModel::CardModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int CardModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_cards.size();
}

QVariant CardModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_cards.size())
        return {};

    const Card &c = m_cards.at(index.row());
    switch (role) {
    case CardIdRole:
        return c.id;
    case ZoneIdRole:
        return c.zoneId;
    case TitleRole:
        return c.title;
    case NotesRole:
        return c.notes;
    case SortRole:
        return c.sort;
    case CreatedAtRole:
        return c.createdAt;
    case UpdatedAtRole:
        return c.updatedAt;
    default:
        return {};
    }
}

QHash<int, QByteArray> CardModel::roleNames() const
{
    return {
        {CardIdRole, "cardId"},
        {ZoneIdRole, "zoneId"},
        {TitleRole, "title"},
        {NotesRole, "notes"},
        {SortRole, "sort"},
        {CreatedAtRole, "createdAt"},
        {UpdatedAtRole, "updatedAt"},
    };
}

void CardModel::reset(QVector<Card> cards)
{
    beginResetModel();
    m_cards = std::move(cards);
    endResetModel();
}
