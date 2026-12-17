# 多用户聊天室（QtChatRoom）

Qt 应用程序开发 · 实验四 —— 基于 `QTcpServer` / `QTcpSocket` 与多线程的客户机/服务器多用户聊天室。

## 功能

- **C/S 模型**：服务器监听端口，客户端通过 IP + 端口接入，JSON 帧（换行分隔）通信。
- **公共广播**：任一客户端发送的公共消息转发给聊天室所有在线成员，不重复、不遗漏。
- **私聊中转（选做）**：客户端之间通过服务器中转私发消息，仅送达指定接收人。
- **在线用户列表**：登录、退出后服务器广播最新用户列表，各端列表保持一致。
- **多线程**：每个接入客户端由独立线程中的 `ClientWorker` 负责套接字读写，跨线程通过 Qt 信号槽（队列连接）通信。
- **异常处理**：空昵称 / 重名登录校验；连接失败、服务器断开给出界面提示；客户端异常退出后清理映射并刷新列表，服务器不崩溃。

## 工程结构

subdirs 工程，包含 `server`、`client` 两个子工程：

| 模块 | 文件 | 说明 |
| --- | --- | --- |
| 服务器 | `server/tcpserver.h/.cpp` | 监听接入、连接管理、广播 / 私聊分发、在线列表维护 |
| 服务器 | `server/clientworker.h/.cpp` | 独立线程内的客户端收发与 JSON 帧解析 |
| 服务器 | `server/serverwindow.h/.cpp` | 服务器界面：启停监听、在线人数、运行日志 |
| 客户端 | `client/chatclient.h/.cpp` | 套接字封装、登录 / 广播 / 私聊发送、帧解析 |
| 客户端 | `client/clientwindow.h/.cpp` | 客户端界面、消息显示、用户列表与接收人下拉框 |
| 测试 | `test_chat.py` | 多客户端并发、广播、私聊、异常断开的无头验证脚本 |

## 通信协议

每条消息为一行 JSON：

```json
// 客户端 -> 服务器
{ "type": "login",  "username": "Alice" }
{ "type": "chat",   "text": "大家好" }
{ "type": "private", "to": "Bob", "text": "你好" }
{ "type": "logout" }

// 服务器 -> 客户端
{ "type": "loginack", "ok": true, "username": "Alice" }
{ "type": "userlist", "users": ["Alice", "Bob", "Carol"] }
{ "type": "message", "from": "Alice", "text": "大家好", "time": "21:52:30" }
{ "type": "private", "from": "Alice", "to": "Bob", "text": "你好", "time": "21:52:58" }
{ "type": "system", "text": "Bob 离开聊天室" }
```

## 构建

环境：Qt 6.7.3（msvc2019_64 套件）、Visual Studio 2022 (MSVC)、qmake / nmake。

```bash
qmake ChatRoom.pro
nmake
# 产物位于 server/release/ChatServer.exe、client/release/ChatClient.exe
```

先启动 `ChatServer.exe`（默认监听 8888 端口），再启动多个 `ChatClient.exe`，填入昵称后连接即可。

## 作者

陈雨彤（2024414300203 软卓2班），Qt 应用程序开发课程实验四。
