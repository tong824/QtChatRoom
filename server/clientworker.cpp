#include "clientworker.h"

#include <QJsonDocument>
#include <QDateTime>

ClientWorker::ClientWorker(qintptr socketDescriptor, QObject *parent)
    : QObject(parent), m_socketDescriptor(socketDescriptor)
{
}

ClientWorker::~ClientWorker()
{
    if (m_socket) {
        m_socket->close();
        m_socket->deleteLater();
    }
}

void ClientWorker::initSocket()
{
    // 在所属线程内创建并绑定 socket，保证事件循环归属正确
    m_socket = new QTcpSocket();
    if (!m_socket->setSocketDescriptor(m_socketDescriptor)) {
        emit logMessage(QStringLiteral("套接字绑定失败：%1").arg(m_socket->errorString()));
        emit aboutToClose();
        return;
    }

    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWorker::onDisconnected);

    emit logMessage(QStringLiteral("新客户端接入，套接字描述符 %1").arg(m_socketDescriptor));
}

void ClientWorker::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    writeFrame(obj);
}

void ClientWorker::onReadyRead()
{
    m_buffer += QString::fromUtf8(m_socket->readAll());
    int idx;
    while ((idx = m_buffer.indexOf(QLatin1Char('\n'))) >= 0) {
        QString line = m_buffer.left(idx).trimmed();
        m_buffer = m_buffer.mid(idx + 1);
        if (!line.isEmpty())
            parseFrame(line);
    }
}

void ClientWorker::parseFrame(const QString &line)
{
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        emit logMessage(QStringLiteral("收到非法 JSON 帧：%1").arg(line));
        return;
    }

    QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("login")) {
        emit loginRequest(this, obj.value(QStringLiteral("username")).toString());
    } else if (type == QLatin1String("chat")) {
        emit chatBroadcast(this, obj.value(QStringLiteral("text")).toString());
    } else if (type == QLatin1String("private")) {
        emit privateMessage(this,
                            obj.value(QStringLiteral("to")).toString(),
                            obj.value(QStringLiteral("text")).toString());
    } else if (type == QLatin1String("logout")) {
        onDisconnected();
    }
}

void ClientWorker::onDisconnected()
{
    emit logMessage(QStringLiteral("客户端 %1 断开连接").arg(m_userName.isEmpty() ? QString::number(m_socketDescriptor) : m_userName));
    emit disconnected(this);
    emit aboutToClose();
}

void ClientWorker::writeFrame(const QJsonObject &obj)
{
    QJsonDocument doc(obj);
    m_socket->write(doc.toJson(QJsonDocument::Compact));
    m_socket->write("\n");
    m_socket->flush();
}
