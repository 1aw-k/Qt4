# QtChatRoom4

Qt 5.12.11 多线程聊天室实验项目。项目采用 `subdirs` 结构，包含服务器端和客户端两个可执行程序。

## 功能

- 多客户端连接与独立工作线程
- JSON 行协议和 TCP 粘包/拆包处理
- 全房间广播
- 用户私聊，由服务器中转
- 在线用户列表同步
- 客户端主动退出和异常断开处理
- 服务器启动、停止状态和运行日志
- 最大 64 个并发连接，使用 `QSemaphore` 限制连接数

## 在 Qt Creator 中构建

1. 打开 `QtChatRoom4.pro`。
2. 选择 `Desktop Qt 5.12.11 MinGW 64-bit` 套件。
3. 执行“构建 > Build All Projects”。
4. Qt Creator 每次切换运行目标时会停止上一个程序，因此同时演示服务器和多个客户端时，推荐使用根目录的 `run-demo.ps1`。

使用 Qt Creator 的 Run 按钮时，Qt Creator 会为程序注入 Qt 运行库路径。

## 同时启动服务器和三个客户端

先完成 Qt Creator 构建，然后运行：

```powershell
powershell -ExecutionPolicy Bypass -File D:\QtProject\QtChatRoom4\run-demo.ps1
```

也可以直接双击项目根目录中的 `start-chatroom.cmd`。

脚本会启动服务器和三个客户端，并在需要时自动部署 Debug 运行库。服务器窗口打开后点击“启动服务器”，再分别登录三个客户端。

## 直接运行 Debug 程序

如果要从资源管理器直接双击 exe，需要先部署 Qt DLL、平台插件和 MinGW 运行库：

```powershell
$env:Path = "D:\Qt\Tools\mingw730_64\bin;D:\Qt\5.12.11\mingw73_64\bin;$env:Path"

& "D:\Qt\5.12.11\mingw73_64\bin\windeployqt.exe" `
  --debug --compiler-runtime --no-translations `
  --no-system-d3d-compiler --no-opengl-sw `
  "D:\QtProject\build-QtChatRoom4-Desktop_Qt_5_12_11_MinGW_64_bit-Debug\chatserver\debug\chatserver.exe"

& "D:\Qt\5.12.11\mingw73_64\bin\windeployqt.exe" `
  --debug --compiler-runtime --no-translations `
  --no-system-d3d-compiler --no-opengl-sw `
  "D:\QtProject\build-QtChatRoom4-Desktop_Qt_5_12_11_MinGW_64_bit-Debug\chatclient\debug\chatclient.exe"
```

## 无界面服务器

服务器支持无界面测试模式：

```powershell
chatserver.exe --headless --port 8888 --exit-after 60
```

运行日志写入当前目录的 `server-headless.log`。

## 消息类型

客户端发送：

- `hello`：登录
- `chat`：广播消息
- `private`：私聊消息
- `quit`：主动退出

服务器发送：

- `login_ok`、`login_error`
- `userlist`
- `chat`、`private`
- `system`、`error`

所有消息均使用 UTF-8 JSON，并以换行符分隔。
