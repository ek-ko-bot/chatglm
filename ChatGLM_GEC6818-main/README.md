# SmartVoice — 嵌入式智能语音助手终端

基于嵌入式 Linux 的智能语音交互终端，集成**实时语音识别**与**大语言模型对话**能力，支持触屏交互、对话历史持久化与滑动浏览。

## 核心功能

- **语音输入** — 一键录音，服务端调用科大讯飞 ASR 引擎实时转写为文字
- **语义理解** — 将识别结果发送至 DeepSeek 大模型，返回高质量回答
- **历史记录** — 所有对话自动持久化至 SQLite 数据库，支持查看、切换历史问答
- **滑动浏览** — 长文本答案支持触屏滑动翻页
- **C/S 架构** — 客户端与服务端分离，通过 TCP + JSON 协议通信，支持多客户端并发

## 系统架构

```
┌─────────────────┐          JSON/TCP           ┌─────────────────────┐
│   QT 客户端      │ ◄─────────────────────────► │   C++ 服务端         │
│   (ARM / x86)    │    4字节长度前缀 + JSON      │   (Linux PC)         │
│                  │                             │                      │
│  ┌─────────────┐ │                             │  ┌────────────────┐  │
│  │ MainWindow  │ │                             │  │   TcpServer    │  │
│  │ QStackedWidget│                             │  │  QThreadPool   │  │
│  ├─────────────┤ │                             │  ├────────────────┤  │
│  │ HistoryPage │ │                             │  │ ClientHandler  │  │
│  │ QListWidget │ │                             │  │   ├─ ASR       │  │
│  └─────────────┘ │                             │  │   └─ LLM       │  │
│  ┌─────────────┐ │                             │  └────────────────┘  │
│  │ ChatHistory │ │                             │                      │
│  │ Model(SQLite)│                             │  ┌────────────────┐  │
│  ├─────────────┤ │                             │  │SpeechRecognizer│  │
│  │NetworkClient│ │                             │  │ (iFlytek SDK)  │  │
│  │ (QThread)   │ │                             │  ├────────────────┤  │
│  ├─────────────┤ │                             │  │ DeepSeekClient │  │
│  │AudioRecorder│ │                             │  │ (HTTP REST)    │  │
│  │ (QProcess)  │ │                             │  └────────────────┘  │
│  └─────────────┘ │                             └─────────────────────┘
└─────────────────┘
```

### 线程模型

| 线程 | 职责 |
|------|------|
| UI 主线程 | QT 事件循环、界面渲染、用户交互 |
| 网络线程 | TCP 连接管理、JSON 帧解析、跨线程信号投递 |
| 线程池 | 服务端每客户端独立工作线程，ASR + LLM 调用互不阻塞 |

## 技术栈

| 层面 | 技术选型 |
|------|----------|
| **语言** | C++17（客户端 + 服务端），少量 C（SDK 桥接层） |
| **UI 框架** | Qt 5.15+ / Qt 6.x Widgets（QStackedWidget、信号/槽） |
| **数据库** | SQLite 3（通过 Qt SQL 模块，线程安全封装） |
| **网络通信** | TCP Socket + 自定义 JSON 协议（4 字节大端长度前缀 + UTF-8 JSON） |
| **语音识别** | 科大讯飞 MSC SDK（`extern "C"` RAII 封装） |
| **大语言模型** | DeepSeek API（QNetworkAccessManager 异步 HTTP，兼容 OpenAI 协议） |
| **音频采集** | ALSA arecord（QProcess 调用，生成 WAV） |
| **构建系统** | CMake 3.16+，Qt5/Qt6 自适应 |
| **并发模型** | QThread + QThreadPool + QMutex + 跨线程信号槽（QueuedConnection） |
| **配置管理** | JSON 配置文件（API Key 与代码分离） |

## 技术亮点

### 1. 现代 C++ 工程实践
- C++17 标准，RAII 资源管理，智能指针消除内存泄漏
- MVC 分层架构：Model（ChatHistoryModel）、View（MainWindow / HistoryPage）、Network（NetworkClient）
- 全量 OOP 设计，22 个类，职责单一

### 2. 自定义通信协议
- 设计 4 字节大端长度前缀 + JSON 消息体的帧协议，解决 TCP 粘包/拆包
- 5 种消息类型：VoiceRequest/Response、ChatRequest/Response、ErrorResponse
- 音频数据 Base64 编码嵌入 JSON，统一数据通道

### 3. 多线程异步架构
- 网络 I/O 运行在独立 QThread，不阻塞 UI
- 服务端 QThreadPool 支撑多客户端并发
- 跨线程信号槽自动 QueuedConnection，线程安全
- DeepSeek HTTP 请求异步非阻塞（QNetworkAccessManager）

### 4. C SDK 安全封装
- 科大讯飞 C API 通过 `extern "C"` 桥接，RAII 管理 MSPLogin/MSPLogout 生命周期
- QTemporaryFile 替代硬编码路径，消除多客户端竞态条件
- 错误码翻译为 Qt 信号，融入事件驱动模型

### 5. 数据持久化
- SQLite 替代内存循环队列，对话历史重启不丢失
- 线程安全设计：每线程独立数据库连接 + QMutex 写串行化
- 支持按 ID 查询、时间排序、全量列表

### 6. 可配置化
- API Key、服务器地址、音频参数均通过 JSON 配置文件加载
- 服务端支持绑定地址、端口、最大客户端数等运行时配置

## 构建与运行

```bash
# 安装依赖 (Ubuntu/Debian)
sudo apt install cmake qtbase5-dev libqt5sql5-sqlite

# 构建
mkdir build && cd build
cmake .. && make -j$(nproc)

# 配置 API Key
cp config/server_config.json.example ~/.voice_assistant/server_config.json
# 编辑 ~/.voice_assistant/server_config.json，填入 DeepSeek API Key

# 启动服务端
./server/voice_server

# 启动客户端
./client/voice_client
```

## 目录结构

```
├── CMakeLists.txt                 # 顶层 CMake
├── cmake/FindMSC.cmake            # iFlytek SDK 查找模块
├── config/                        # 配置文件模板
├── common/                        # 共享协议层（JSON 序列化 + 消息帧）
├── client/                        # QT 客户端
│   ├── config/                    #   配置管理
│   ├── model/                     #   SQLite 数据模型
│   ├── network/                   #   QThread TCP 客户端
│   ├── audio/                     #   音频录制（QProcess + arecord）
│   └── ui/                        #   QT 界面（主窗口 + 历史页）
├── server/                        # C++ 服务端
│   ├── config/                    #   服务端配置
│   ├── network/                   #   TCP 服务器 + 客户端处理器
│   ├── asr/                       #   语音识别封装（iFlytek extern "C"）
│   └── ai/                        #   DeepSeek API 客户端
├── Include/                       # iFlytek C SDK 头文件
└── msc/                           # iFlytek 运行时库
```

## 硬件平台

- **目标平台**：GEC6818 ARM 开发板（800×480 LCD + 电容触摸 + 麦克风）
- **开发平台**：Ubuntu 24.04 x86_64
- 客户端可同时在桌面 Linux 运行与调试

## License

MIT
