#include "net/HttpServer.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>

namespace {
constexpr int kMaxBodySize = 16 * 1024 * 1024;
constexpr int kMaxHeaderSize = 64 * 1024;

const char *statusText(int status)
{
    switch (status) {
    case 200:
        return "OK";
    case 400:
        return "Bad Request";
    case 401:
        return "Unauthorized";
    case 404:
        return "Not Found";
    case 405:
        return "Method Not Allowed";
    case 413:
        return "Payload Too Large";
    case 500:
        return "Internal Server Error";
    default:
        return "Error";
    }
}
} // namespace

HttpResponse HttpResponse::json(const QByteArray &body, int status)
{
    HttpResponse r;
    r.status = status;
    r.contentType = "application/json";
    r.body = body;
    return r;
}

HttpResponse HttpResponse::error(int status, const QString &message)
{
    QJsonObject o;
    o[QStringLiteral("error")] = message;
    return json(QJsonDocument(o).toJson(QJsonDocument::Compact), status);
}

HttpServer::HttpServer(Handler handler, QObject *parent)
    : QObject(parent)
    , m_handler(std::move(handler))
    , m_server(new QTcpServer(this))
{
    connect(m_server, &QTcpServer::newConnection, this, &HttpServer::onNewConnection);
}

bool HttpServer::listen(const QHostAddress &address, quint16 port, QString *error)
{
    if (!m_server->listen(address, port)) {
        if (error)
            *error = m_server->errorString();
        return false;
    }
    return true;
}

quint16 HttpServer::port() const
{
    return m_server->serverPort();
}

void HttpServer::onNewConnection()
{
    while (QTcpSocket *socket = m_server->nextPendingConnection()) {
        m_buffers.insert(socket, QByteArray());
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { onReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
            m_buffers.remove(socket);
            socket->deleteLater();
        });
    }
}

void HttpServer::onReadyRead(QTcpSocket *socket)
{
    if (!m_buffers.contains(socket))
        return;

    QByteArray &buffer = m_buffers[socket];
    buffer += socket->readAll();

    const int headerEnd = buffer.indexOf("\r\n\r\n");
    if (headerEnd < 0) {
        if (buffer.size() > kMaxHeaderSize) {
            reply(socket, HttpResponse::error(400, QStringLiteral("header too large")));
        }
        return;
    }

    HttpRequest request;
    const QByteArray head = buffer.left(headerEnd);
    const QList<QByteArray> lines = head.split('\n');
    const QList<QByteArray> requestLine = lines.value(0).trimmed().split(' ');
    if (requestLine.size() < 3) {
        reply(socket, HttpResponse::error(400, QStringLiteral("malformed request line")));
        return;
    }
    request.method = QString::fromLatin1(requestLine.at(0));
    request.target = QString::fromUtf8(requestLine.at(1));

    for (int i = 1; i < lines.size(); ++i) {
        const QByteArray line = lines.at(i).trimmed();
        const int colon = line.indexOf(':');
        if (colon <= 0)
            continue;
        request.headers.insert(line.left(colon).trimmed().toLower(), line.mid(colon + 1).trimmed());
    }

    const int contentLength = request.headers.value("content-length", "0").toInt();
    if (contentLength < 0 || contentLength > kMaxBodySize) {
        reply(socket, HttpResponse::error(413, QStringLiteral("body too large")));
        return;
    }

    const int bodyStart = headerEnd + 4;
    if (buffer.size() - bodyStart < contentLength)
        return;

    request.body = buffer.mid(bodyStart, contentLength);
    buffer.clear();

    HttpResponse response;
    try {
        response = m_handler(request);
    } catch (const std::exception &e) {
        response = HttpResponse::error(500, QString::fromUtf8(e.what()));
    }
    reply(socket, response);
}

void HttpServer::reply(QTcpSocket *socket, const HttpResponse &response)
{
    m_buffers.remove(socket);

    QByteArray out;
    out += "HTTP/1.1 " + QByteArray::number(response.status) + ' ' + statusText(response.status) + "\r\n";
    out += "Content-Type: " + response.contentType + "\r\n";
    out += "Content-Length: " + QByteArray::number(response.body.size()) + "\r\n";
    out += "Connection: close\r\n\r\n";
    out += response.body;

    socket->write(out);
    socket->disconnectFromHost();
}
