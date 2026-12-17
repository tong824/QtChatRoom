#include "serverwindow.h"
#include "tcpserver.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSpinBox>
#include <QLabel>
#include <QTextBrowser>
#include <QListWidget>
#include <QDateTime>

ServerWindow::ServerWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("聊天室服务器端（多线程）"));
    resize(720, 520);

    m_server = new TcpServer(this);

    m_portSpin = new QSpinBox;
    m_portSpin->setRange(1024, 65535);
    m_portSpin->setValue(8888);

    m_btnToggle = new QPushButton(QStringLiteral("启动服务器"));
    m_statusLabel = new QLabel(QStringLiteral("状态：未启动"));
    m_countLabel = new QLabel(QStringLiteral("在线人数：0"));

    QHBoxLayout *topLayout = new QHBoxLayout;
    topLayout->addWidget(new QLabel(QStringLiteral("端口：")));
    topLayout->addWidget(m_portSpin);
    topLayout->addWidget(m_btnToggle);
    topLayout->addWidget(m_statusLabel);
    topLayout->addStretch();
    topLayout->addWidget(m_countLabel);

    m_logBrowser = new QTextBrowser;
    m_logBrowser->setReadOnly(true);

    m_userList = new QListWidget;
    m_userList->setMaximumWidth(180);

    QHBoxLayout *midLayout = new QHBoxLayout;
    midLayout->addWidget(m_logBrowser, 1);
    midLayout->addWidget(m_userList);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(topLayout);
    mainLayout->addLayout(midLayout);

    connect(m_btnToggle, &QPushButton::clicked, this, &ServerWindow::toggleServer);
    connect(m_server, &TcpServer::logMessage, this, &ServerWindow::appendLog);
    connect(m_server, &TcpServer::clientCountChanged, this, &ServerWindow::onCountChanged);

    // 启动后自动监听默认端口，便于演示与测试
    toggleServer();
}

void ServerWindow::toggleServer()
{
    if (m_server->isListening()) {
        m_server->stop();
        m_btnToggle->setText(QStringLiteral("启动服务器"));
        m_statusLabel->setText(QStringLiteral("状态：未启动"));
        m_portSpin->setEnabled(true);
        m_userList->clear();
    } else {
        quint16 port = static_cast<quint16>(m_portSpin->value());
        if (m_server->start(port)) {
            m_btnToggle->setText(QStringLiteral("停止服务器"));
            m_statusLabel->setText(QStringLiteral("状态：监听中"));
            m_portSpin->setEnabled(false);
        }
    }
}

void ServerWindow::appendLog(const QString &msg)
{
    QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    m_logBrowser->append(QStringLiteral("[%1] %2").arg(time, msg));
}

void ServerWindow::onCountChanged(int count)
{
    m_countLabel->setText(QStringLiteral("在线人数：%1").arg(count));
    m_userList->clear();
    m_userList->addItems(m_server->onlineUsers());
}
