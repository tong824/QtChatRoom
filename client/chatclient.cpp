#include "chatclient.h"

#include <QJsonDocument>
#include <QJsonArray>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
{
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ChatClient::onError);
}

ChatClient::~ChatClient()
{
    if (m_socket)
        m_socket->close();
}

void ChatClient::connectToServer(const QString &host, quint16 port, const QString &userName)
{
    m_userName = userName.trimmed();
    m_buffer.clear();
    m_socket->abort();
    m_socket->connectToHost(host, port);
}

void ChatClient::sendChat(const QString &text)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("chat"));
    obj.insert(QStringLiteral("text"), text);
    writeFrame(obj);
}

void ChatClient::sendPrivate(const QString &to, const QString &text)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("private"));
    obj.insert(QStringLiteral("to"), to);
    obj.insert(QStringLiteral("text"), text);
    writeFrame(obj);
}

void ChatClient::disconnectFromServer()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        QJsonObject obj;
        obj.insert(QStringLiteral("type"), QStringLiteral("logout"));
        writeFrame(obj);
        m_socket->flush();
    }
    m_socket->close();
}

bool ChatClient::isConnected() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

void ChatClient::onConnected()
{
    QJsonObject login;
    login.insert(QStringLiteral("type"), QStringLiteral("login"));
    login.insert(QStringLiteral("username"), m_userName);
    writeFrame(login);
    emit connectedOk();
}

void ChatClient::onReadyRead()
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

void ChatClient::parseFrame(const QString &line)
{
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return;
    emit messageReceived(doc.object());
}

void ChatClient::onDisconnected()
{
    emit disconnectedFromServer();
}

void ChatClient::onError(QAbstractSocket::SocketError socketError)
{
    Q_UNUSED(socketError);
    emit errorOccurred(m_socket->errorString());
}

void ChatClient::writeFrame(const QJsonObject &obj)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    QJsonDocument doc(obj);
    m_socket->write(doc.toJson(QJsonDocument::Compact));
    m_socket->write("\n");
    m_socket->flush();
}
