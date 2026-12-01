#include "core/Board.h"
#include "core/CardFilterModel.h"
#include "app/AppSettings.h"
#include "net/ApiServer.h"
#include "net/SyncClient.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <qqml.h>

#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {

const char *kAppName = "flowboard";

struct Options {
    QString dbPath;
    bool serve = false;
    QString host = QStringLiteral("127.0.0.1");
    int port = 8770;
    QString token;
    bool syncOnce = false;
    QString server;
    bool dump = false;
    QString addCard;
    QString addZone;
    QString zoneId;
    QString screenshot;
};

QString defaultDbPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/flowboard.db");
}

void applyIdentity()
{
    QCoreApplication::setApplicationName(QLatin1String(kAppName));
}

void applyUiScale()
{
    qputenv(AppSettings::kBaseScaleEnv, qgetenv("QT_SCALE_FACTOR"));
    qputenv(AppSettings::kBasePolicyEnv, qgetenv("QT_SCALE_FACTOR_ROUNDING_POLICY"));

    const qreal scale = AppSettings::storedScale();
    if (std::abs(scale - 1.0) < 0.001)
        return;

    qputenv("QT_SCALE_FACTOR", QByteArray::number(scale));
    qputenv("QT_SCALE_FACTOR_ROUNDING_POLICY", "PassThrough");
}

bool isHeadlessInvocation(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("--serve") || arg == QLatin1String("--sync") || arg == QLatin1String("--dump")
            || arg == QLatin1String("--add-card") || arg == QLatin1String("--add-zone") || arg == QLatin1String("--help")
            || arg == QLatin1String("-h") || arg == QLatin1String("-?"))
            return true;
    }
    return false;
}

Options parseOptions(const QCoreApplication &app)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("плавающая канбан-доска flowboard"));
    parser.addHelpOption();

    const QCommandLineOption dbOption(QStringLiteral("db"), QStringLiteral("sqlite-файл доски"), QStringLiteral("path"));
    const QCommandLineOption serveOption(QStringLiteral("serve"), QStringLiteral("запустить сервер синхронизации"));
    const QCommandLineOption hostOption(QStringLiteral("host"), QStringLiteral("адрес сервера (127.0.0.1)"), QStringLiteral("addr"));
    const QCommandLineOption portOption(QStringLiteral("port"), QStringLiteral("порт сервера (8770)"), QStringLiteral("n"));
    const QCommandLineOption tokenOption(QStringLiteral("token"), QStringLiteral("токен X-Flow-Token"), QStringLiteral("token"));
    const QCommandLineOption syncOption(QStringLiteral("sync"), QStringLiteral("синхронизироваться один раз и выйти"));
    const QCommandLineOption serverOption(QStringLiteral("server"), QStringLiteral("базовый url сервера"), QStringLiteral("url"));
    const QCommandLineOption dumpOption(QStringLiteral("dump"), QStringLiteral("напечатать доску в json"));
    const QCommandLineOption addCardOption(QStringLiteral("add-card"), QStringLiteral("добавить карточку"), QStringLiteral("title"));
    const QCommandLineOption addZoneOption(QStringLiteral("add-zone"), QStringLiteral("добавить зону"), QStringLiteral("title"));
    const QCommandLineOption zoneIdOption(QStringLiteral("zone-id"), QStringLiteral("зона для --add-card"), QStringLiteral("id"));
    const QCommandLineOption screenshotOption(QStringLiteral("screenshot"), QStringLiteral("снять окно в файл и выйти"), QStringLiteral("file"));

    parser.addOptions({dbOption, serveOption, hostOption, portOption, tokenOption, syncOption, serverOption,
                       dumpOption, addCardOption, addZoneOption, zoneIdOption, screenshotOption});
    parser.process(app);

    Options options;
    options.dbPath = parser.value(dbOption);
    if (options.dbPath.isEmpty())
        options.dbPath = defaultDbPath();
    options.serve = parser.isSet(serveOption);
    options.host = parser.isSet(hostOption) ? parser.value(hostOption) : options.host;
    if (parser.isSet(portOption)) {
        bool ok = false;
        options.port = parser.value(portOption).toInt(&ok);
        if (!ok || options.port <= 0 || options.port > 65535) {
            std::cerr << "flowboard: --port должен быть 1..65535" << std::endl;
            parser.showHelp(1);
        }
    }
    options.token = parser.value(tokenOption);
    options.syncOnce = parser.isSet(syncOption);
    options.server = parser.value(serverOption);
    options.dump = parser.isSet(dumpOption);
    options.addCard = parser.value(addCardOption);
    options.addZone = parser.value(addZoneOption);
    options.zoneId = parser.value(zoneIdOption);
    options.screenshot = parser.value(screenshotOption);
    return options;
}

int runHeadless(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    applyIdentity();
    const Options options = parseOptions(app);

    if (options.serve) {
        Store store(options.dbPath);
        store.open();
        ApiServer server(&store, options.token);
        const QHostAddress address(options.host);
        if (address.isNull())
            throw std::runtime_error(QStringLiteral("bad --host %1").arg(options.host).toStdString());
        QString error;
        if (!server.listen(address, static_cast<quint16>(options.port), &error))
            throw std::runtime_error(QStringLiteral("cannot listen on %1:%2: %3")
                                         .arg(options.host)
                                         .arg(options.port)
                                         .arg(error)
                                         .toStdString());

        std::cout << QStringLiteral("flowboard server on http://%1:%2 (db %3)")
                         .arg(options.host)
                         .arg(server.port())
                         .arg(options.dbPath)
                         .toStdString()
                  << std::endl;
        return app.exec();
    }

    if (options.syncOnce) {
        Store store(options.dbPath);
        store.open();
        SyncClient sync(&store);
        sync.setPersistSettings(false);
        if (!options.server.isEmpty())
            sync.setServerUrl(options.server);
        if (!options.token.isEmpty())
            sync.setToken(options.token);
        sync.setEnabled(true);
        if (sync.serverUrl().isEmpty())
            throw std::runtime_error("--sync needs --server <url>");

        const bool ok = sync.syncBlocking(20000);
        std::cout << sync.status().toStdString() << std::endl;
        return ok ? 0 : 1;
    }

    Board board(options.dbPath, false);

    if (!options.addZone.isEmpty())
        board.addZone(options.addZone);

    if (!options.addCard.isEmpty()) {
        QString zoneId = options.zoneId;
        if (zoneId.isEmpty())
            zoneId = board.defaultZoneId();
        if (zoneId.isEmpty())
            zoneId = board.addZone(QStringLiteral("Входящие"));
        if (zoneId.isEmpty())
            throw std::runtime_error("cannot create a zone for the card");
        const QString cardId = board.addCard(zoneId, options.addCard);
        if (cardId.isEmpty())
            throw std::runtime_error("cannot create the card");
        std::cout << cardId.toStdString() << std::endl;
    }

    if (options.dump) {
        QJsonObject snapshot;
        QJsonArray zones;
        for (int i = 0; i < board.zones()->count(); ++i) {
            const QVariantMap row = board.zones()->get(i);
            QJsonObject zone;
            for (auto it = row.cbegin(); it != row.cend(); ++it)
                zone.insert(it.key(), QJsonValue::fromVariant(it.value()));
            zones.append(zone);
        }
        QJsonArray cards;
        for (const Card &card : board.store()->cards())
            cards.append(card.toJson());
        snapshot[QStringLiteral("zones")] = zones;
        snapshot[QStringLiteral("cards")] = cards;
        std::cout << QJsonDocument(snapshot).toJson(QJsonDocument::Indented).toStdString();
    }

    return 0;
}

int runGui(int argc, char **argv)
{
    applyIdentity();
    applyUiScale();
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QGuiApplication app(argc, argv);
    const Options options = parseOptions(app);

    Board board(options.dbPath);
    SyncClient sync(board.store());
    AppSettings appSettings;

    QObject::connect(&sync, &SyncClient::boardChanged, &board, &Board::reload);
    QObject::connect(&board, &Board::changed, &sync, [&sync] { sync.scheduleSync(); });
    QObject::connect(&board, &Board::errorOccurred, [](const QString &message) {
        qWarning("flowboard: %s", qPrintable(message));
    });

    qmlRegisterType<CardFilterModel>("Flowboard", 1, 0, "CardFilterModel");
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/Theme.qml")), "Flowboard", 1, 0, "Theme");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("board"), &board);
    engine.rootContext()->setContextProperty(QStringLiteral("sync"), &sync);
    engine.rootContext()->setContextProperty(QStringLiteral("appSettings"), &appSettings);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));

    if (engine.rootObjects().isEmpty())
        return 1;

    if (!options.screenshot.isEmpty()) {
        const QString path = options.screenshot;
        QTimer::singleShot(1200, &app, [&engine, path] {
            auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
            if (!window)
                return;
            if (!window->grabWindow().save(path))
                qWarning("flowboard: cannot save screenshot to %s", qPrintable(path));
            QCoreApplication::quit();
        });
    }

    return app.exec();
}

} // namespace

int main(int argc, char **argv)
{
    try {
        if (isHeadlessInvocation(argc, argv))
            return runHeadless(argc, argv);
        return runGui(argc, argv);
    } catch (const std::exception &e) {
        std::cerr << "flowboard: " << e.what() << std::endl;
        return 1;
    }
}
