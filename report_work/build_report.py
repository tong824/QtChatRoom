# -*- coding: utf-8 -*-
import os
import docx
from docx.shared import Cm, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

BASE = r"C:\Users\86134\Desktop\ChatRoomExperiment4"
SRC = os.path.join(BASE, "report_work", "source.docx")
OUT = os.path.join(BASE, "2024414300203陈雨彤-实验4-多线程程序设计.docx")
IMG = os.path.join(BASE, "docs", "screenshots")

doc = docx.Document(SRC)

# ---------- 表头填写 ----------
hdr = doc.tables[0]
def set_cell(cell, text):
    cell.paragraphs[0].clear() if False else None
    p = cell.paragraphs[0]
    for r in list(p.runs):
        r._element.getparent().remove(r._element)
    run = p.add_run(text)
    run.font.size = Pt(10.5)

set_cell(hdr.rows[1].cells[1], "陈雨彤")
set_cell(hdr.rows[1].cells[3], "2024414300203")
set_cell(hdr.rows[1].cells[5], "软卓2班")
set_cell(hdr.rows[2].cells[1], "8B")
set_cell(hdr.rows[2].cells[3], "2026 年 12 月 17 日")
set_cell(hdr.rows[2].cells[5], "刘文果")

body_cell = hdr.rows[4].cells[0]
paras = body_cell.paragraphs

# ---------- 工具函数 ----------
def add_after(ref_para):
    new_p = OxmlElement("w:p")
    ref_para._p.addnext(new_p)
    from docx.text.paragraph import Paragraph
    return Paragraph(new_p, ref_para._parent)

def style_run(run, size=10.5, bold=False, mono=False, color=None):
    run.font.size = Pt(size)
    run.font.bold = bold
    run.font.name = "Consolas" if mono else "宋体"
    run._element.rPr.rFonts.set(qn("w:eastAsia"), "宋体" if not mono else "Consolas")
    if color:
        run.font.color.rgb = RGBColor(*color)

def insert_code(ref, code):
    p = add_after(ref)
    lines = code.split("\n")
    first = p.add_run(lines[0])
    style_run(first, size=9, mono=True)
    for ln in lines[1:]:
        br = p.add_run()
        br.add_break()
        r = p.add_run(ln)
        style_run(r, size=9, mono=True)
    return p

def insert_image(ref, fname, width=13.0):
    p = add_after(ref)
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.add_run().add_picture(os.path.join(IMG, fname), width=Cm(width))
    return p

def insert_caption(ref, text):
    p = add_after(ref)
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run(text)
    style_run(r, size=9, color=(110, 110, 110))
    return p

def insert_text(ref, text, bold=False, size=10.5):
    p = add_after(ref)
    r = p.add_run(text)
    style_run(r, size=size, bold=bold)
    return p

# ---------- 七个步骤：代码 + 截图 ----------
STEPS = [
    {
        "code": "# ChatRoom.pro（subdirs 工程）\nTEMPLATE = subdirs\nSUBDIRS += \\\n    server \\\n    client\n\n# server/server.pro\nQT += core gui network widgets\nTARGET = ChatServer\nTEMPLATE = app\nCONFIG += c++17",
        "img": "full-3online.png",
        "caption": "图 1  subdirs 工程整体运行界面（服务器 + 多客户端）",
    },
    {
        "code": "// 服务器窗口：启停监听、在线人数与运行日志槽函数\nvoid ServerWindow::toggleServer()\n{\n    if (m_server->isListening()) {\n        m_server->stop();\n        m_btnToggle->setText(\"启动服务器\");\n    } else {\n        if (m_server->start(static_cast<quint16>(m_portSpin->value())))\n            m_btnToggle->setText(\"停止服务器\");\n    }\n}\nvoid ServerWindow::appendLog(const QString &msg)\n{\n    QString t = QDateTime::currentDateTime().toString(\"HH:mm:ss\");\n    m_logBrowser->append(QString(\"[%1] %2\").arg(t, msg));\n}",
        "img": "server.png",
        "caption": "图 2  服务器端运行日志与在线人数",
    },
    {
        "code": "// 每个接入客户端分配独立线程，Worker 移入该线程\nvoid TcpServer::incomingConnection(qintptr socketDescriptor)\n{\n    QThread *thread = new QThread();\n    ClientWorker *worker = new ClientWorker(socketDescriptor);\n    worker->moveToThread(thread);\n    connect(thread, &QThread::started, worker, &ClientWorker::initSocket);\n    connect(worker, &ClientWorker::loginRequest, this, &TcpServer::onLogin);\n    connect(worker, &ClientWorker::chatBroadcast, this, &TcpServer::onBroadcast);\n    connect(worker, &ClientWorker::privateMessage, this, &TcpServer::onPrivate);\n    connect(worker, &ClientWorker::disconnected, this, &TcpServer::onDisconnect);\n    connect(thread, &QThread::finished, worker, &ClientWorker::deleteLater);\n    connect(thread, &QThread::finished, thread, &QThread::deleteLater);\n    thread->start();\n}",
        "img": "server.png",
        "caption": "图 3  服务器端多线程接入与通讯",
    },
    {
        "code": "// 客户端：连接成功后发送登录帧\nvoid ChatClient::connectToServer(const QString &host, quint16 port, const QString &userName)\n{\n    m_userName = userName.trimmed();\n    m_socket->abort();\n    m_socket->connectToHost(host, port);\n}\nvoid ChatClient::onConnected()\n{\n    QJsonObject login;\n    login.insert(\"type\", \"login\");\n    login.insert(\"username\", m_userName);\n    writeFrame(login);\n    emit connectedOk();\n}",
        "img": "alice.png",
        "caption": "图 4  客户端连接、登录与消息收发",
    },
    {
        "code": "// 服务器端按 JSON 帧类型分发\nvoid ClientWorker::parseFrame(const QString &line)\n{\n    QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8());\n    QJsonObject obj = doc.object();\n    const QString type = obj.value(\"type\").toString();\n    if (type == \"login\")\n        emit loginRequest(this, obj.value(\"username\").toString());\n    else if (type == \"chat\")\n        emit chatBroadcast(this, obj.value(\"text\").toString());\n    else if (type == \"private\")\n        emit privateMessage(this, obj.value(\"to\").toString(),\n                           obj.value(\"text\").toString());\n}",
        "img": "server.png",
        "caption": "图 5  服务器端 JSON 解析与消息分发",
    },
    {
        "code": "// 客户端：解析 userlist 同步用户列表与私聊接收人下拉框\nvoid ClientWindow::onMessage(const QJsonObject &obj)\n{\n    if (obj.value(\"type\").toString() == \"userlist\") {\n        QJsonArray arr = obj.value(\"users\").toArray();\n        QStringList users;\n        for (const QJsonValue &v : arr) users << v.toString();\n        m_userList->addItems(users);\n        m_recipientCombo->clear();\n        m_recipientCombo->addItem(\"公共消息\");\n        for (const QString &u : users)\n            if (u != m_client->userName()) m_recipientCombo->addItem(u);\n    }\n}",
        "img": "bob.png",
        "caption": "图 6  客户端 JSON 解析与用户列表同步",
    },
    {
        "code": "// 客户退出：移除映射、广播更新后的用户列表与系统提示\nvoid TcpServer::onDisconnect(ClientWorker *worker)\n{\n    if (m_workerName.contains(worker)) {\n        QString name = m_workerName.take(worker);\n        m_nameWorker.remove(name);\n        QJsonObject sys;\n        sys.insert(\"type\", \"system\");\n        sys.insert(\"text\", QString(\"%1 离开聊天室\").arg(name));\n        broadcast(sys);\n        refreshUserList();\n    }\n}",
        "img": "carol.png",
        "caption": "图 7  客户退出后的用户列表更新",
    },
]

anchors = [p for p in body_cell.paragraphs if p.text.strip() == "主要代码及运行结果截图"]
assert len(anchors) == 7, f"anchors={len(anchors)}"

for anchor, step in zip(anchors, STEPS):
    ref = anchor
    ref = insert_code(ref, step["code"])
    if step["img"]:
        ref = insert_image(ref, step["img"])
        ref = insert_caption(ref, step["caption"])

# ---------- Github 日志 ----------
gh_anchor = next(p for p in body_cell.paragraphs if p.text.strip() == "提交github上与实验4相关日志")
ref = gh_anchor
ref = insert_text(ref, "本地提交历史（git log --oneline，按开发阶段分多次提交）：", bold=True)
git_log = (
    "ebd9a1a  chore: 构建部署脚本与多客户端并发/异常测试脚本\n"
    "5dc3442  feat: 客户端界面与 Socket 通讯、用户列表与私聊中转\n"
    "956e359  feat: 服务器界面：启停监听、在线人数与运行日志\n"
    "d7b0a4b  feat: 创建 subdirs 工程，服务器多线程接入与通讯框架"
)
ref = insert_code(ref, git_log)
ref = insert_text(ref, "远程仓库：https://github.com/tong824/QtChatRoom （main 分支）")

# ---------- 测试结果 ----------
test_anchor = next(p for p in body_cell.paragraphs
                   if p.text.strip().startswith("录制测试视频"))
ref = test_anchor
tests = [
    ("测试 1：三个及以上客户端同时在线",
     "Alice、Bob、Carol 依次连接 127.0.0.1:8888 并登录，服务器“在线人数”显示为 3，"
     "三个客户端右侧用户列表均为 Bob、Carol、Alice，列表保持一致。"),
    ("测试 2：公共广播消息",
     "Alice 发送“大家好，我是 Alice”，Bob、Carol 均收到该广播；随后 Bob 发送公共消息，"
     "Alice、Carol 同步收到，消息没有重复或遗漏。"),
    ("测试 3：客户端主动退出后的列表变化",
     "某客户端点击“断开连接”主动退出，服务器日志记录该用户退出，其余在线客户端用户列表"
     "移除该成员、在线人数减一，并收到“XX 离开聊天室”的系统提示。"),
    ("测试 4：客户端异常断开（不发送退出帧）",
     "直接关闭某客户端进程（不发送 logout），服务器通过 disconnected 信号检测到连接断开，"
     "清理该客户端映射并广播更新后的用户列表，服务器进程未崩溃，其余客户端不受影响。"),
    ("测试 5：私聊中转（选做）",
     "Alice 在接收人下拉框选择 Bob 后发送私聊消息，消息经服务器中转仅送达 Bob，"
     "Carol 不会收到该私聊内容。"),
]
for title, desc in tests:
    ref = insert_text(ref, title, bold=True)
    ref = insert_text(ref, desc)

# ---------- 实验总结 ----------
sum_anchor = next(p for p in body_cell.paragraphs if p.text.strip().startswith("出错分析"))
ref = sum_anchor

ref = insert_text(ref, "一、出错分析与解决", bold=True)
issues = [
    "中文命名的工程目录在 MSVC/nmake 构建时被 ANSI 代码页破坏，qmake 生成的 Makefile 中路径乱码、找不到源文件；"
    "解决方式是将工程放到纯 ASCII 路径下完成 qmake 与 nmake 构建。",
    "跨线程访问套接字存在风险：AI 初稿在服务器线程直接调用工作线程的发送方法。"
    "解决方式是通过 QMetaObject::invokeMethod 以队列方式调用 Worker 的 sendJson 槽，保证套接字只在所属线程读写。",
    "登录阶段未处理空昵称与重名昵称：补充服务器端校验，空昵称或重名时回 loginack(ok=false) 并提示，合法用户才加入在线列表。",
    "客户端异常退出后若不清理映射，会出现残留用户与错误的用户列表；在 disconnected 槽中移除 Worker 映射并重新广播 userlist。",
]
for it in issues:
    ref = insert_text(ref, "· " + it)

ref = insert_text(ref, "二、AI 辅助开发记录（代表性过程）", bold=True)
ai = [
    ("问题", "多线程聊天室服务器如何为每个接入客户端分配线程，并在多线程间安全地广播 JSON 消息。"),
    ("提示词", "“用 Qt 的 QTcpServer 实现多线程聊天室：每个客户端对应一个 QThread，ClientWorker 通过 moveToThread 移入线程；"
              "登录、广播、私聊以信号发回服务器线程，服务器再跨线程把 JSON 投递给对应客户端；说明线程职责、对象所属线程与跨线程通信方式。”"),
    ("AI 方案", "incomingConnection 中为每个套接字描述符创建 QThread 与 ClientWorker 并 moveToThread；"
              "login/chat/private 转换为信号回到服务器线程处理；deliver 使用 invokeMethod 队列调用 Worker::sendJson。"),
    ("并发/运行验证", "启动 3 个客户端并发登录，检查服务器在线人数与各端用户列表；发送公共广播与私聊；"
              "再强制关闭一个客户端，结合服务器日志核对退出清理与列表更新。"),
    ("发现的问题", "AI 初稿在服务器线程直接操作工作线程的 socket，属于跨线程访问；且缺少重名/空昵称校验和异常退出的映射清理。"),
    ("自己的修改", "改为队列式跨线程调用；补充登录校验；在断开槽中清理映射并刷新用户列表；补充连接失败、服务器断开的界面提示。"),
]
for k, v in ai:
    p = add_after(ref)
    r1 = p.add_run(k + "："); style_run(r1, bold=True)
    r2 = p.add_run(v); style_run(r2)
    ref = p

ref = insert_text(ref, "三、实验总结", bold=True)
summary = [
    "本实验完成了基于客户机/服务器模型的多用户聊天室：服务器使用 QTcpServer 监听，每个客户端由独立线程中的 ClientWorker "
    "负责套接字读写；客户端使用 QTcpSocket 与服务器交互，双方以换行分隔的 JSON 帧通信，支持登录、公共广播、私聊中转与在线用户列表同步。",
    "线程职责上，ClientWorker 承担对应客户端的收发与帧解析，TcpServer 承担连接管理、消息分发与在线列表维护；"
    "Worker 属于各自的子线程，服务器与界面位于主线程，跨线程通信全部借助 Qt 信号槽（队列连接）完成，未在子线程中直接操作界面。",
    "界面响应方面，套接字读写由事件循环异步驱动，耗时操作不在界面线程执行；连接失败、服务器断开时客户端给出状态与系统提示，"
    "避免界面卡死。选做的线程池（QThreadPool + QRunnable）暂未展开，当前一线程一客户端的模型可作为后续改造为线程池复用线程的基础。",
]
for s in summary:
    ref = insert_text(ref, s)

doc.save(OUT)
print("saved:", OUT)
