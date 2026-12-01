#pragma once

#include <QSortFilterProxyModel>

class CardModel;

class CardFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_PROPERTY(CardModel *cardModel READ cardModel WRITE setCardModel NOTIFY cardModelChanged)
    Q_PROPERTY(QString zoneId READ zoneId WRITE setZoneId NOTIFY zoneIdChanged)

public:
    explicit CardFilterModel(QObject *parent = nullptr);

    CardModel *cardModel() const { return m_cardModel; }
    void setCardModel(CardModel *model);

    QString zoneId() const { return m_zoneId; }
    void setZoneId(const QString &zoneId);

signals:
    void cardModelChanged();
    void zoneIdChanged();

private:
    CardModel *m_cardModel = nullptr;
    QString m_zoneId;
};
