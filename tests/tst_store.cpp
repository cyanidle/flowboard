#include "app/AppSettings.h"
#include "core/Board.h"
#include "core/CardModel.h"
#include "core/Store.h"
#include "core/ZoneModel.h"

#include <QProcessEnvironment>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

class TestStore : public QObject
{
    Q_OBJECT

private slots:
    void savesAndLoadsCards();
    void appliesLastWriteWins();
    void tombstonesAreInvisibleButSynced();
    void moveCardReordersTargetZone();
    void moveCardDownWithinZone();
    void snapsZoneGeometryToGrid();
    void addsZoneAtGridPoint();
    void clampsScale();
    void restartEnvironmentDropsOwnScale();
    void deleteZoneRemovesItsCards();
};

static QString boardPath(const QTemporaryDir &dir)
{
    return dir.filePath(QStringLiteral("board.db"));
}

void TestStore::savesAndLoadsCards()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    {
        Store store(boardPath(dir));
        store.open();

        Zone zone;
        zone.id = QStringLiteral("z1");
        zone.title = QStringLiteral("Сейчас");
        zone.updatedAt = 1000;
        zone.dirty = true;
        store.saveZone(zone);

        Card card;
        card.id = QStringLiteral("c1");
        card.zoneId = QStringLiteral("z1");
        card.title = QStringLiteral("позвонить");
        card.createdAt = 1000;
        card.updatedAt = 1000;
        card.dirty = true;
        store.saveCard(card);

        QCOMPARE(store.zones().size(), 1);
        QCOMPARE(store.cards().size(), 1);
        QCOMPARE(store.dirtyCards().size(), 1);
    }

    Store reopened(boardPath(dir));
    reopened.open();
    QCOMPARE(reopened.zones().size(), 1);
    QCOMPARE(reopened.cards().at(0).title, QStringLiteral("позвонить"));
    QCOMPARE(reopened.dirtyCards().size(), 1);
}

void TestStore::appliesLastWriteWins()
{
    QTemporaryDir dir;
    Store store(boardPath(dir));
    store.open();

    Zone zone;
    zone.id = QStringLiteral("z1");
    zone.title = QStringLiteral("свежая");
    zone.updatedAt = 2000;
    zone.dirty = true;
    store.saveZone(zone);

    Zone stale = zone;
    stale.title = QStringLiteral("старая");
    stale.updatedAt = 1500;
    QVERIFY(!store.applyRemoteZone(stale));
    QCOMPARE(store.zone(QStringLiteral("z1")).title, QStringLiteral("свежая"));

    Zone fresh = zone;
    fresh.title = QStringLiteral("новее");
    fresh.updatedAt = 3000;
    QVERIFY(store.applyRemoteZone(fresh));
    QCOMPARE(store.zone(QStringLiteral("z1")).title, QStringLiteral("новее"));
    QCOMPARE(store.zone(QStringLiteral("z1")).dirty, false);
}

void TestStore::tombstonesAreInvisibleButSynced()
{
    QTemporaryDir dir;
    Store store(boardPath(dir));
    store.open();

    Card card;
    card.id = QStringLiteral("c1");
    card.zoneId = QStringLiteral("z1");
    card.title = QStringLiteral("удалить меня");
    card.updatedAt = 1000;
    store.saveCard(card);

    card.deleted = true;
    card.updatedAt = 2000;
    card.seq = 5;
    store.saveCard(card);

    QCOMPARE(store.cards().size(), 0);
    QCOMPARE(store.cards(true).size(), 1);
    QCOMPARE(store.cardsSince(4).size(), 1);
    QCOMPARE(store.cardsSince(5).size(), 0);
}

void TestStore::moveCardReordersTargetZone()
{
    QTemporaryDir dir;
    Board board(boardPath(dir), false);

    const QString zoneA = board.addZone(QStringLiteral("A"));
    const QString zoneB = board.addZone(QStringLiteral("B"));
    QVERIFY(!zoneA.isEmpty());
    QVERIFY(!zoneB.isEmpty());

    const QString first = board.addCard(zoneB, QStringLiteral("первая"));
    const QString second = board.addCard(zoneB, QStringLiteral("вторая"));
    const QString moving = board.addCard(zoneA, QStringLiteral("переезжает"));

    QVERIFY(board.moveCard(moving, zoneB, 0));

    QVector<QString> order;
    for (const Card &c : board.store()->cards()) {
        if (c.zoneId == zoneB)
            order.append(c.id);
    }
    QCOMPARE(order, (QVector<QString>{moving, first, second}));
}

void TestStore::moveCardDownWithinZone()
{
    QTemporaryDir dir;
    Board board(boardPath(dir), false);

    const QString zoneId = board.addZone(QStringLiteral("A"));
    const QString first = board.addCard(zoneId, QStringLiteral("A"));
    const QString second = board.addCard(zoneId, QStringLiteral("B"));
    const QString third = board.addCard(zoneId, QStringLiteral("C"));

    QVERIFY(board.moveCard(first, zoneId, 2));

    QVector<QString> order;
    for (const Card &c : board.store()->cards()) {
        if (c.zoneId == zoneId)
            order.append(c.id);
    }
    QCOMPARE(order, (QVector<QString>{second, first, third}));
}

void TestStore::snapsZoneGeometryToGrid()
{
    QTemporaryDir dir;
    Board board(boardPath(dir), false);

    const QString zoneId = board.addZone(QStringLiteral("A"));
    QVERIFY(board.setZoneGeometry(zoneId, 113, 47, 313, 407));

    const Zone zone = board.store()->zone(zoneId);
    QCOMPARE(zone.x, 120.0);
    QCOMPARE(zone.y, 40.0);
    QCOMPARE(zone.w, 320.0);
    QCOMPARE(zone.h, 400.0);
}

void TestStore::addsZoneAtGridPoint()
{
    QTemporaryDir dir;
    Board board(boardPath(dir), false);

    const QString zoneId = board.addZoneAt(QStringLiteral("Из меню"), 713, 447);
    QVERIFY(!zoneId.isEmpty());

    const Zone zone = board.store()->zone(zoneId);
    QCOMPARE(zone.x, 720.0);
    QCOMPARE(zone.y, 440.0);
}

void TestStore::clampsScale()
{
    QCOMPARE(AppSettings::clampScale(0.1), AppSettings::kMinScale);
    QCOMPARE(AppSettings::clampScale(5.0), AppSettings::kMaxScale);
    QCOMPARE(AppSettings::clampScale(1.5), 1.5);
}

void TestStore::restartEnvironmentDropsOwnScale()
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("QT_SCALE_FACTOR"), QStringLiteral("1.5"));
    env.insert(QStringLiteral("QT_SCALE_FACTOR_ROUNDING_POLICY"), QStringLiteral("PassThrough"));
    env.insert(QStringLiteral("FLOWBOARD_BASE_SCALE"), QString());
    env.insert(QStringLiteral("FLOWBOARD_BASE_SCALE_POLICY"), QString());

    const QProcessEnvironment child = AppSettings::environmentForRestart(env);
    QVERIFY(!child.contains(QStringLiteral("QT_SCALE_FACTOR")));
    QVERIFY(!child.contains(QStringLiteral("QT_SCALE_FACTOR_ROUNDING_POLICY")));
    QVERIFY(!child.contains(QStringLiteral("FLOWBOARD_BASE_SCALE")));

    QProcessEnvironment session = QProcessEnvironment::systemEnvironment();
    session.insert(QStringLiteral("QT_SCALE_FACTOR"), QStringLiteral("2"));
    session.insert(QStringLiteral("FLOWBOARD_BASE_SCALE"), QStringLiteral("1.25"));

    const QProcessEnvironment restored = AppSettings::environmentForRestart(session);
    QCOMPARE(restored.value(QStringLiteral("QT_SCALE_FACTOR")), QStringLiteral("1.25"));
}

void TestStore::deleteZoneRemovesItsCards()
{
    QTemporaryDir dir;
    Board board(boardPath(dir), false);

    const QString zoneId = board.addZone(QStringLiteral("A"));
    board.addCard(zoneId, QStringLiteral("одна"));
    board.addCard(zoneId, QStringLiteral("две"));

    QVERIFY(board.deleteZone(zoneId));
    QCOMPARE(board.zones()->count(), 0);
    QCOMPARE(board.cards()->rowCount(), 0);
    QCOMPARE(board.store()->cards(true).size(), 2);
}

QTEST_MAIN(TestStore)
#include "tst_store.moc"
