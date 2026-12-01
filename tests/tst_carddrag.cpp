#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QtTest>
#include <qqml.h>

#include <memory>

class TestCardDrag : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void dragStartsOnMove();
    void clickOpensEditor();

private:
    std::unique_ptr<QQuickView> openCard();
};

void TestCardDrag::initTestCase()
{
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/Theme.qml")), "Flowboard", 1, 0, "Theme");
}

std::unique_ptr<QQuickView> TestCardDrag::openCard()
{
    auto view = std::make_unique<QQuickView>();
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->setSource(QUrl(QStringLiteral("qrc:/CardView.qml")));
    if (view->status() != QQuickView::Ready) {
        if (!view->errors().isEmpty())
            qWarning("%s", qPrintable(view->errors().constFirst().toString()));
        return nullptr;
    }

    view->resize(320, 200);
    view->show();
    if (!QTest::qWaitForWindowExposed(view.get()))
        return nullptr;

    QQuickItem *card = view->rootObject();
    card->setProperty("cardId", QStringLiteral("c1"));
    card->setProperty("title", QStringLiteral("карточка"));
    card->setProperty("width", 280);
    QTest::qWait(20);
    return view;
}

void TestCardDrag::dragStartsOnMove()
{
    auto view = openCard();
    QVERIFY(view);

    QQuickItem *card = view->rootObject();
    QSignalSpy activated(card, SIGNAL(activated(QString)));
    QSignalSpy dragStarted(card, SIGNAL(dragStarted(QString,qreal,qreal,qreal,qreal)));
    QSignalSpy dragFinished(card, SIGNAL(dragFinished(QString,qreal,qreal)));

    QTest::mousePress(view.get(), Qt::LeftButton, Qt::NoModifier, QPoint(30, 20));
    for (int y = 28; y <= 90; y += 8) {
        QTest::mouseMove(view.get(), QPoint(30, y));
        QTest::qWait(5);
    }
    QTest::mouseRelease(view.get(), Qt::LeftButton, Qt::NoModifier, QPoint(30, 90));

    QCOMPARE(dragStarted.count(), 1);
    QCOMPARE(dragFinished.count(), 1);
    QCOMPARE(activated.count(), 0);
}

void TestCardDrag::clickOpensEditor()
{
    auto view = openCard();
    QVERIFY(view);

    QQuickItem *card = view->rootObject();
    QSignalSpy activated(card, SIGNAL(activated(QString)));
    QSignalSpy dragStarted(card, SIGNAL(dragStarted(QString,qreal,qreal,qreal,qreal)));

    QTest::mousePress(view.get(), Qt::LeftButton, Qt::NoModifier, QPoint(30, 20));
    QTest::mouseRelease(view.get(), Qt::LeftButton, Qt::NoModifier, QPoint(30, 20));

    QCOMPARE(dragStarted.count(), 0);
    QCOMPARE(activated.count(), 1);
}

QTEST_MAIN(TestCardDrag)
#include "tst_carddrag.moc"
