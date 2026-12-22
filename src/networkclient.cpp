#include "networkclient.h"

#include <QJsonObject>
#include <QJsonDocument>

NetworkClient::NetworkClient(QObject* parent) : QObject(parent) {
    socket = new QTcpSocket(this);

    connect(socket, &QTcpSocket::connected, this, &NetworkClient::onConnected);
    connect(socket, &QTcpSocket::disconnected, this, &NetworkClient::onDisconnected);
    connect(socket, &QTcpSocket::readyRead, this, &NetworkClient::onReadyRead);
    connect(socket, &QAbstractSocket::errorOccurred, this, &NetworkClient::onError);
}

void NetworkClient::connectToServer(const QString& ip, quint16 port) {
    if (socket->state() != QAbstractSocket::UnconnectedState) {
        socket->abort();
    }
    receiveBuffer.clear();

    socket->connectToHost(ip, port);
}

bool NetworkClient::isConnected() {
    return socket->state() == QAbstractSocket::ConnectedState;
}

void NetworkClient::sendJson(const QString& json) {
    if (!isConnected()) return;

    socket->write(json.toUtf8() + '\n');
    socket->flush();
}

void NetworkClient::sendNewRequest(const QString& requestId,
                                   const QString& title,
                                   const QString& category,
                                   const QString& location,
                                   const QString& poster) {
    QJsonObject obj;
    obj["type"] = "new_request";
    obj["request_id"] = requestId;
    obj["title"] = title;
    obj["category"] = category;
    obj["location"] = location;
    obj["poster"] = poster;
    obj["status"] = "open";

    QJsonDocument doc(obj);
    sendJson(doc.toJson(QJsonDocument::Compact));
}

void NetworkClient::sendAccept(const QString& requestId, const QString& acceptedBy) {
    QJsonObject obj;
    obj["type"] = "accept_request";
    obj["request_id"] = requestId;
    obj["accepted_by"] = acceptedBy;
    obj["status"] = "accepted";

    QJsonDocument doc(obj);
    sendJson(doc.toJson(QJsonDocument::Compact));
}

void NetworkClient::sendClose(const QString& requestId) {
    QJsonObject obj;
    obj["type"] = "close_request";
    obj["request_id"] = requestId;
    obj["status"] = "closed";

    QJsonDocument doc(obj);
    sendJson(doc.toJson(QJsonDocument::Compact));
}

void NetworkClient::onConnected() {
    emit connectedToServer();
}

void NetworkClient::onDisconnected() {
    emit disconnectedFromServer();
}

void NetworkClient::onReadyRead() {
    receiveBuffer.append(socket->readAll());
    constexpr qsizetype maxFrameSize = 65536;
    while (true) {
        const qsizetype end = receiveBuffer.indexOf('\n');
        if (end < 0) {
            if (receiveBuffer.size() > maxFrameSize) socket->abort();
            return;
        }
        if (end > maxFrameSize) {
            socket->abort();
            receiveBuffer.clear();
            return;
        }
        QByteArray data = receiveBuffer.left(end);
        receiveBuffer.remove(0, end + 1);

        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isNull() || !doc.isObject()) {
            continue;
        }

        QJsonObject obj = doc.object();
        QString type = obj["type"].toString();
        QString requestId = obj["request_id"].toString();
        QString title = obj["title"].toString();
        QString category = obj["category"].toString();
        QString location = obj["location"].toString();
        QString poster = obj["poster"].toString();
        QString status = obj["status"].toString();

        if (poster.isEmpty()) {
            poster = obj["accepted_by"].toString();
        }

        emit messageReceived(type, requestId, title, category, location, poster, status);
    }
}

void NetworkClient::onError(QAbstractSocket::SocketError err) {
    Q_UNUSED(err);
    emit connectionError(socket->errorString());
}
