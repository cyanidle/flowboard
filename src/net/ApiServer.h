#pragma once

#include "net/HttpServer.h"

#include <QObject>
#include <QString>
#include <QUrlQuery>

class Store;

class ApiServer : public QObject
{
    Q_OBJECT

public:
    explicit ApiServer(Store *store, QString token, QObject *parent = nullptr);

    bool listen(const QHostAddress &address, quint16 port, QString *error);
    quint16 port() const;

    HttpResponse handle(const HttpRequest &request);

private:
    HttpResponse changesGet(const QUrlQuery &query);
    HttpResponse changesPost(const QByteArray &body);
    bool authorized(const HttpRequest &request) const;

    Store *m_store;
    QString m_token;
    HttpServer *m_http;
};
