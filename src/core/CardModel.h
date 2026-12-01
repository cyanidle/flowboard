#pragma once

#include "core/Entities.h"

#include <QAbstractListModel>
#include <QVector>

class CardModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        CardIdRole = Qt::UserRole + 1,
        ZoneIdRole,
        TitleRole,
        NotesRole,
        SortRole,
        CreatedAtRole,
        UpdatedAtRole,
    };

    explicit CardModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void reset(QVector<Card> cards);

private:
    QVector<Card> m_cards;
};
