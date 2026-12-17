# 实验5：共享桌面聊天室（Qt 5.12 / C++）

基于 Qt 网络模块与信号槽机制实现的 C/S 架构多人在线聊天室，包含服务器端与客户端两个子工程。

## 实验内容

- 用 Qt Designer 设计服务器端（启动/停止按钮 + 服务器日志）和客户端（登录页 + 聊天页）界面；
- 用 `QTcpServer` / `QTcpSocket` 实现服务器与多客户端之间的 TCP 通讯；
- 用 `QDataStream` 成帧 + JSON 序列化定义应用层协议；
- 用信号槽实现连接、登录、聊天消息广播、用户上下线通知与用户列表同步。

## 工程结构

```
lab5.pro                  # 子工程：ChatServer + ChatClient
ChatServer/
    mainwindow.*          # 服务器窗口：启动/停止按钮 + 服务器日志
    chatserver.*          # QTcpServer 子类：监听、客户端集合、广播、JSON 分发
    serverworker.*        # 每个连接一个对象：收包、解析 JSON、发包
ChatClient/
    mainwindow.*          # 登录页 / 聊天页（QStackedWidget 切换）
    chatclient.*          # 封装 QTcpSocket：连接、收包、发 JSON
```

## 基本原理

### 1. TCP 连接与多客户端

- 服务器端 `ChatServer` 继承 `QTcpServer`，监听固定端口 `1967`（`QHostAddress::Any`）；
- 重写 `incomingConnection(qintptr socketDescriptor)`，为每个新连接创建一个 `ServerWorker`
  对象（内部包装一个 `QTcpSocket`），并加入 `m_clients` 集合；
- 客户端 `ChatClient` 封装 `QTcpSocket`，连接、断开、可读等状态通过 Qt 信号通知
  `MainWindow`，由槽函数更新界面。

### 2. 数据成帧与 JSON 协议

- 直接发 JSON 文本无法区分消息边界，因此用 `QDataStream` 写 `QByteArray`：先写 4 字节长度
  前缀，再写 UTF-8 的 JSON 文本；
- 接收端 `startTransaction()` / `commitTransaction()` 读取，没有收全就回滚等待下次
  `readyRead`；
- JSON 文本用 `QJsonDocument` / `QJsonObject` 解析和构造，`type` 字段区分消息类型：

| type | 方向 | 字段 | 说明 |
|---|---|---|---|
| `login` | C→S | `text`（昵称） | 连接建立后发送昵称 |
| `newuser` | S→其他 C | `username` | 有新人登录时广播 |
| `userlist` | S→登录者 | `userlist`（数组，自己带 `*`） | 登录成功后下发全量在线列表 |
| `message` | C→S→全 C | `text`、`sender` | 聊天消息，服务器补 `sender` 后广播 |
| `userdisconnected` | S→全 C | `username` | 有人断开连接时广播 |
| `loginerror` | S→登录者 | `text` | 昵称被占用时拒绝登录 |

### 3. 界面与信号槽

- 客户端用 `QStackedWidget` 管理「登录页 / 聊天页」：连接成功后切到聊天页，退出后切回登录页；
- 聊天页左侧 `QListWidget` 显示在线用户（自己带 `*`），右侧 `QTextEdit` 显示聊天记录，
  底部输入框配合「发送」按钮发出消息；
- 服务器窗口的 `QPlainTextEdit` 实时追加日志（连接、登录、收发 JSON、断开等）；
- 所有界面操作与网络事件都通过 `connect()` 绑定的信号槽完成，避免阻塞主线程。
