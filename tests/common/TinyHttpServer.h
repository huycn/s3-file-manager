#pragma once

// A minimal HTTP/1.1 server on 127.0.0.1 for tests: answers each request with the response set
// for its path (the end of the request target, so it also works as an HTTP proxy, which gets
// absolute URLs), records the request heads, and can demand proxy credentials (407) first.

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>

struct TinyResponse
{
    int status = 200;
    QByteArray body;
    QByteArray extraHeaders; // "Name: value\r\n" lines
};

class TinyHttpServer : public QTcpServer
{
public:
    QHash<QString, TinyResponse> routes; // path ("/latest.json") -> response; others get 404
    QStringList requests;                // request heads, in order (Qt 6.8 sends lowercase names)
    QByteArray requiredProxyAuth;        // e.g. "bob:pw": 407 until Proxy-Authorization matches
    bool dropConnections = false;        // close each connection at once, without an answer

    TinyHttpServer()
    {
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket* socket = nextPendingConnection()) {
                if (dropConnections) {
                    socket->abort();
                    socket->deleteLater();
                    continue;
                }
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket] { serve(socket); });
                connect(socket, &QTcpSocket::disconnected, socket, [this, socket] {
                    m_buffers.remove(socket);
                    socket->deleteLater();
                });
            }
        });
        listen(QHostAddress::LocalHost);
    }

    QString base() const { return QStringLiteral("http://127.0.0.1:%1").arg(serverPort()); }

private:
    void serve(QTcpSocket* socket)
    {
        QByteArray& buffer = m_buffers[socket];
        buffer += socket->readAll();
        const qsizetype end = buffer.indexOf("\r\n\r\n");
        if (end < 0)
            return;
        const QByteArray head = buffer.left(end);
        buffer.clear();
        requests << QString::fromLatin1(head);

        if (!requiredProxyAuth.isEmpty()
            && header(head, "proxy-authorization") != "Basic " + requiredProxyAuth.toBase64()) {
            reply(socket, {407, {}, "Proxy-Authenticate: Basic realm=\"test\"\r\n"});
            return;
        }
        const QList<QByteArray> requestLine = head.left(head.indexOf("\r\n")).split(' ');
        QString target = requestLine.size() > 1 ? QString::fromLatin1(requestLine[1]) : QString();
        if (const qsizetype scheme = target.indexOf(QLatin1String("://")); scheme >= 0) // proxy form
            target = target.mid(target.indexOf(u'/', scheme + 3));
        reply(socket, routes.value(target, TinyResponse{404, "not found", {}}));
    }

    // The value of a header; names are case-insensitive (Qt 6.8 sends them in lowercase).
    static QByteArray header(const QByteArray& head, const QByteArray& name)
    {
        for (const QByteArray& line : head.split('\n')) {
            const qsizetype colon = line.indexOf(':');
            if (colon > 0 && line.left(colon).trimmed().toLower() == name)
                return line.mid(colon + 1).trimmed();
        }
        return {};
    }

    static void reply(QTcpSocket* socket, const TinyResponse& r)
    {
        const QByteArray reason = r.status == 200 ? "OK"
                                  : r.status == 302 ? "Found"
                                  : r.status == 404 ? "Not Found"
                                  : r.status == 407 ? "Proxy Authentication Required"
                                                    : "Status";
        socket->write("HTTP/1.1 " + QByteArray::number(r.status) + ' ' + reason + "\r\n" + r.extraHeaders
                      + "Content-Length: " + QByteArray::number(r.body.size())
                      + "\r\nConnection: close\r\n\r\n" + r.body);
        socket->disconnectFromHost();
    }

    QHash<QTcpSocket*, QByteArray> m_buffers;
};
