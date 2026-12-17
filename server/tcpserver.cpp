#include "tcpserver.h"
#include "clientworker.h"

#include <QThread>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>

TcpServer::TcpServer(QObject *parent)
    : QTcpServer(parent)
{
}

TcpServer::~TcpServer()
{
    stop();
}

bool TcpServer::start(quint16 port)
{
    if (!listen(QHostAddress::Any, port)) {
        emit logMessage(QStringLiteral("监听端口 %1 失败：%2").arg(port).arg(errorString()));
        return false;
    }
    emit logMessage(QStringLiteral("服务器已启动，监听端口 %1").arg(port));
    return true;
}

void TcpServer::stop()
{
    if (isListening()) {
        emit logMessage(QStringLiteral("服务器停止监听，断开所有客户端"));
        // 通知所有在线客户端退出
        QJsonObject sys;
        sys.insert(QStringLiteral("type"), QStringLiteral("system"));
        sys.insert(QStringLiteral("text"), QStringLiteral("服务器已关闭"));
        broadcast(sys);
        close();
    }
}

bool TcpServer::isListening() const
{
    return QTcpServer::isListening();
}

int TcpServer::onlineCount() const
{
    return m_workerName.size();
}

QStringList TcpServer::onlineUsers() const
{
    return m_nameWorker.keys();
}

void TcpServer::incomingConnection(qintptr socketDescriptor)
{
    // 每个客户端分配一个独立线程，Worker 在该线程内操作 socket
    QThread *thread = new QThread();
    ClientWorker *worker = new ClientWorker(socketDescriptor);
    worker->moveToThread(thread);

    connect(thread, &QThread::started, worker, &ClientWorker::initSocket);
    connect(worker, &ClientWorker::loginRequest, this, &TcpServer::onLogin);
    connect(worker, &ClientWorker::chatBroadcast, this, &TcpServer::onBroadcast);
    connect(worker, &ClientWorker::privateMessage, this, &TcpServer::onPrivate);
    connect(worker, &ClientWorker::disconnected, this, &TcpServer::onDisconnect);
    connect(worker, &ClientWorker::logMessage, this, &TcpServer::logMessage);
    connect(worker, &ClientWorker::aboutToClose, thread, &QThread::quit);
    connect(thread, &QThread::finished, worker, &ClientWorker::deleteLater);
    connect(thread, &QThread::finished, thread, &QThread::deleteLater);

    thread->start();
}

void TcpServer::onLogin(ClientWorker *worker, const QString &userName)
{
    QString name = userName.trimmed();
    if (name.isEmpty()) {
        QJsonObject ack;
        ack.insert(QStringLiteral("type"), QStringLiteral("loginack"));
        ack.insert(QStringLiteral("ok"), false);
        ack.insert(QStringLiteral("text"), QStringLiteral("用户名不能为空"));
        deliver(worker, ack);
        return;
    }

    if (m_nameWorker.contains(name)) {
        QJsonObject ack;
        ack.insert(QStringLiteral("type"), QStringLiteral("loginack"));
        ack.insert(QStringLiteral("ok"), false);
        ack.insert(QStringLiteral("text"), QStringLiteral("用户名已被占用：") + name);
        deliver(worker, ack);
        return;
    }

    registerWorker(worker, name);

    QJsonObject ack;
    ack.insert(QStringLiteral("type"), QStringLiteral("loginack"));
    ack.insert(QStringLiteral("ok"), true);
    ack.insert(QStringLiteral("username"), name);
    deliver(worker, ack);

    QJsonObject sys;
    sys.insert(QStringLiteral("type"), QStringLiteral("system"));
    sys.insert(QStringLiteral("text"), QStringLiteral("%1 进入聊天室").arg(name));
    broadcast(sys);

    refreshUserList();
    emit logMessage(QStringLiteral("用户 %1 登录，当前在线 %2 人").arg(name).arg(onlineCount()));
}

void TcpServer::onBroadcast(ClientWorker *worker, const QString &text)
{
    if (!m_workerName.contains(worker))
        return;
    QString from = m_workerName.value(worker);

    QJsonObject msg;
    msg.insert(QStringLiteral("type"), QStringLiteral("message"));
    msg.insert(QStringLiteral("from"), from);
    msg.insert(QStringLiteral("text"), text);
    msg.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")));
    broadcast(msg);
}

void TcpServer::onPrivate(ClientWorker *worker, const QString &to, const QString &text)
{
    if (!m_workerName.contains(worker))
        return;
    QString from = m_workerName.value(worker);
    ClientWorker *target = m_nameWorker.value(to.trimmed(), nullptr);

    QJsonObject priv;
    priv.insert(QStringLiteral("type"), QStringLiteral("private"));
    priv.insert(QStringLiteral("from"), from);
    priv.insert(QStringLiteral("to"), to.trimmed());
    priv.insert(QStringLiteral("text"), text);
    priv.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")));

    if (target) {
        deliver(target, priv);
        deliver(worker, priv); // 回传给发送方，便于确认私聊已送达
        emit logMessage(QStringLiteral("私聊：%1 -> %2").arg(from, to.trimmed()));
    } else {
        QJsonObject sys;
        sys.insert(QStringLiteral("type"), QStringLiteral("system"));
        sys.insert(QStringLiteral("text"), QStringLiteral("对方不在线：") + to.trimmed());
        deliver(worker, sys);
    }
}

void TcpServer::onDisconnect(ClientWorker *worker)
{
    if (m_workerName.contains(worker)) {
        QString name = m_workerName.value(worker);
        unregisterWorker(worker);

        QJsonObject sys;
        sys.insert(QStringLiteral("type"), QStringLiteral("system"));
        sys.insert(QStringLiteral("text"), QStringLiteral("%1 离开聊天室").arg(name));
        broadcast(sys);

        refreshUserList();
        emit logMessage(QStringLiteral("用户 %1 退出，当前在线 %2 人").arg(name).arg(onlineCount()));
    }
}

void TcpServer::registerWorker(ClientWorker *worker, const QString &name)
{
    m_workerName.insert(worker, name);
    m_nameWorker.insert(name, worker);
    emit clientCountChanged(onlineCount());
}

void TcpServer::unregisterWorker(ClientWorker *worker)
{
    QString name = m_workerName.take(worker);
    if (!name.isEmpty())
        m_nameWorker.remove(name);
    emit clientCountChanged(onlineCount());
}

void TcpServer::broadcast(const QJsonObject &obj)
{
    for (ClientWorker *w : m_workerName.keys())
        deliver(w, obj);
}

void TcpServer::deliver(ClientWorker *worker, const QJsonObject &obj)
{
    // Worker 位于独立线程，使用队列方式跨线程调用其 sendJson 槽
    QMetaObject::invokeMethod(worker, "sendJson", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, obj));
}

void TcpServer::refreshUserList()
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("userlist"));
    QJsonArray arr;
    const QStringList users = onlineUsers();
    for (const QString &u : users)
        arr.append(u);
    obj.insert(QStringLiteral("users"), arr);
    broadcast(obj);
}
