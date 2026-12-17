#include "clientwindow.h"
#include "chatclient.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>
#include <QComboBox>
#include <QTextBrowser>
#include <QListWidget>
#include <QLabel>
#include <QDateTime>
#include <QJsonArray>
#include <QColor>

ClientWindow::ClientWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("聊天室客户端"));
    resize(640, 520);

    m_client = new ChatClient(this);

    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"));
    m_portSpin = new QSpinBox;
    m_portSpin->setRange(1024, 65535);
    m_portSpin->setValue(8888);
    m_userEdit = new QLineEdit;
    m_userEdit->setPlaceholderText(QStringLiteral("输入昵称"));
    m_btnConnect = new QPushButton(QStringLiteral("连接服务器"));

    QHBoxLayout *topLayout = new QHBoxLayout;
    topLayout->addWidget(new QLabel(QStringLiteral("服务器：")));
    topLayout->addWidget(m_hostEdit);
    topLayout->addWidget(new QLabel(QStringLiteral("端口：")));
    topLayout->addWidget(m_portSpin);
    topLayout->addWidget(new QLabel(QStringLiteral("昵称：")));
    topLayout->addWidget(m_userEdit);
    topLayout->addWidget(m_btnConnect);

    m_chatBrowser = new QTextBrowser;
    m_chatBrowser->setReadOnly(true);

    m_userList = new QListWidget;
    m_userList->setMaximumWidth(160);

    QHBoxLayout *midLayout = new QHBoxLayout;
    midLayout->addWidget(m_chatBrowser, 1);
    midLayout->addWidget(m_userList);

    m_recipientCombo = new QComboBox;
    m_recipientCombo->addItem(QStringLiteral("公共消息"));
    m_msgEdit = new QLineEdit;
    m_msgEdit->setPlaceholderText(QStringLiteral("输入消息，回车发送"));
    m_btnSend = new QPushButton(QStringLiteral("发送"));
    m_btnSend->setEnabled(false);

    QHBoxLayout *bottomLayout = new QHBoxLayout;
    bottomLayout->addWidget(new QLabel(QStringLiteral("接收人：")));
    bottomLayout->addWidget(m_recipientCombo);
    bottomLayout->addWidget(m_msgEdit, 1);
    bottomLayout->addWidget(m_btnSend);

    m_statusLabel = new QLabel(QStringLiteral("状态：未连接"));

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(topLayout);
    mainLayout->addLayout(midLayout);
    mainLayout->addLayout(bottomLayout);
    mainLayout->addWidget(m_statusLabel);

    connect(m_btnConnect, &QPushButton::clicked, this, &ClientWindow::toggleConnect);
    connect(m_btnSend, &QPushButton::clicked, this, &ClientWindow::sendMessage);
    connect(m_msgEdit, &QLineEdit::returnPressed, this, &ClientWindow::sendMessage);
    connect(m_client, &ChatClient::messageReceived, this, &ClientWindow::onMessage);
    connect(m_client, &ChatClient::connectedOk, this, &ClientWindow::onConnectedOk);
    connect(m_client, &ChatClient::disconnectedFromServer, this, &ClientWindow::onDisconnected);
    connect(m_client, &ChatClient::errorOccurred, this, &ClientWindow::onError);
}

void ClientWindow::toggleConnect()
{
    if (m_client->isConnected() || m_loggedIn) {
        m_client->disconnectFromServer();
        resetAfterDisconnect();
        return;
    }

    QString host = m_hostEdit->text().trimmed();
    QString user = m_userEdit->text().trimmed();
    if (host.isEmpty() || user.isEmpty()) {
        appendStyled(QStringLiteral("请填写服务器地址和昵称"), QColor(200, 0, 0));
        return;
    }
    m_client->connectToServer(host, static_cast<quint16>(m_portSpin->value()), user);
}

void ClientWindow::sendMessage()
{
    if (!m_loggedIn)
        return;
    QString text = m_msgEdit->text().trimmed();
    if (text.isEmpty())
        return;

    QString recipient = m_recipientCombo->currentText();
    if (recipient == QStringLiteral("公共消息")) {
        m_client->sendChat(text);
    } else {
        m_client->sendPrivate(recipient, text);
    }
    m_msgEdit->clear();
}

void ClientWindow::onMessage(const QJsonObject &obj)
{
    const QString type = obj.value(QStringLiteral("type")).toString();
    const QString time = obj.value(QStringLiteral("time")).toString();

    if (type == QLatin1String("loginack")) {
        bool ok = obj.value(QStringLiteral("ok")).toBool();
        if (ok) {
            m_loggedIn = true;
            m_statusLabel->setText(QStringLiteral("状态：已登录 %1").arg(m_client->userName()));
            m_btnConnect->setText(QStringLiteral("断开连接"));
            m_btnSend->setEnabled(true);
            m_hostEdit->setEnabled(false);
            m_portSpin->setEnabled(false);
            m_userEdit->setEnabled(false);
        } else {
            appendStyled(QStringLiteral("登录失败：") + obj.value(QStringLiteral("text")).toString(),
                         QColor(200, 0, 0));
            onDisconnected();
        }
    } else if (type == QLatin1String("userlist")) {
        QStringList users;
        QJsonArray arr = obj.value(QStringLiteral("users")).toArray();
        for (const QJsonValue &v : arr)
            users << v.toString();

        m_userList->clear();
        m_userList->addItems(users);

        QString self = m_client->userName();
        m_recipientCombo->blockSignals(true);
        m_recipientCombo->clear();
        m_recipientCombo->addItem(QStringLiteral("公共消息"));
        for (const QString &u : users) {
            if (u != self)
                m_recipientCombo->addItem(u);
        }
        m_recipientCombo->blockSignals(false);
    } else if (type == QLatin1String("message")) {
        QString from = obj.value(QStringLiteral("from")).toString();
        QString text = obj.value(QStringLiteral("text")).toString();
        appendStyled(QStringLiteral("[%1] <b>%2</b>：%3").arg(time, from, text),
                     QColor(0, 0, 0));
    } else if (type == QLatin1String("private")) {
        QString from = obj.value(QStringLiteral("from")).toString();
        QString to = obj.value(QStringLiteral("to")).toString();
        QString text = obj.value(QStringLiteral("text")).toString();
        appendStyled(QStringLiteral("[%1] <i>(私聊) %2 → %3</i>：%4").arg(time, from, to, text),
                     QColor(150, 60, 160));
    } else if (type == QLatin1String("system")) {
        appendStyled(QStringLiteral("<i>系统：%1</i>").arg(obj.value(QStringLiteral("text")).toString()),
                     QColor(120, 120, 120));
    }
}

void ClientWindow::onConnectedOk()
{
    m_statusLabel->setText(QStringLiteral("状态：已连接，正在登录…"));
}

void ClientWindow::onDisconnected()
{
    if (m_loggedIn)
        appendStyled(QStringLiteral("<i>与服务器断开连接</i>"), QColor(200, 0, 0));
    resetAfterDisconnect();
}

void ClientWindow::onError(const QString &msg)
{
    appendStyled(QStringLiteral("连接错误：") + msg, QColor(200, 0, 0));
}

void ClientWindow::resetAfterDisconnect()
{
    m_loggedIn = false;
    m_btnConnect->setText(QStringLiteral("连接服务器"));
    m_btnSend->setEnabled(false);
    m_statusLabel->setText(QStringLiteral("状态：未连接"));
    m_hostEdit->setEnabled(true);
    m_portSpin->setEnabled(true);
    m_userEdit->setEnabled(true);
    m_userList->clear();
    m_recipientCombo->blockSignals(true);
    m_recipientCombo->clear();
    m_recipientCombo->addItem(QStringLiteral("公共消息"));
    m_recipientCombo->blockSignals(false);
}

void ClientWindow::appendStyled(const QString &html, const QColor &color)
{
    m_chatBrowser->append(QStringLiteral("<span style=\"color:%1\">%2</span>")
                          .arg(color.name(), html));
}
