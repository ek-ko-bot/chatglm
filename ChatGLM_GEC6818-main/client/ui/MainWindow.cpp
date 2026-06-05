#include "MainWindow.h"
#include "HistoryPage.h"
#include "../model/ChatHistoryModel.h"
#include "../network/NetworkClient.h"
#include "../audio/AudioRecorder.h"
#include "../../common/MessageTypes.h"
#include "../../common/Protocol.h"

#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QThread>
#include <QJsonObject>
#include <QJsonDocument>
#include <QUuid>
#include <QDebug>

// Shared stylesheet constants — easy to swap between desktop and embedded
static const char* kStyleSheet = R"(
    QWidget {
        background-color: #FFFFFF;
        color: #333333;
        font-family: "Noto Sans CJK SC", "WenQuanYi Micro Hei", sans-serif;
    }
    QLabel#questionLabel {
        font-size: 18px;
        color: #1a1a1a;
        padding: 4px 8px;
        background-color: #F5F5F5;
        border: 1px solid #DDD;
        border-radius: 4px;
    }
    QLineEdit#textInput {
        font-size: 16px;
        padding: 4px 8px;
        border: 2px solid #BBB;
        border-radius: 4px;
        background-color: #FFF;
    }
    QLineEdit#textInput:focus {
        border-color: #4A90D9;
    }
    QTextEdit#answerDisplay {
        font-size: 16px;
        color: #333;
        background-color: #FAFAFA;
        border: 1px solid #DDD;
        border-radius: 4px;
        padding: 8px;
    }
    QPushButton {
        font-size: 18px;
        color: #FFF;
        border: none;
        border-radius: 6px;
        padding: 8px;
    }
    QPushButton:hover {
        opacity: 0.9;
    }
    QPushButton:pressed {
        opacity: 0.75;
    }
    QPushButton#voiceBtn {
        background-color: #FF9500;
    }
    QPushButton#sendTextBtn {
        background-color: #34C759;
        font-size: 16px;
    }
    QPushButton#semanticBtn {
        background-color: #007AFF;
    }
    QPushButton#historyBtn {
        background-color: #8E8E93;
    }
)";

MainWindow::MainWindow(ChatHistoryModel* model,
                       NetworkClient* networkClient,
                       QThread* networkThread,
                       AudioRecorder* recorder,
                       QWidget* parent)
    : QWidget(parent)
    , m_model(model)
    , m_networkClient(networkClient)
    , m_networkThread(networkThread)
    , m_recorder(recorder)
{
    setWindowTitle("Voice Assistant — Desktop");
    setFixedSize(800, 480);
    setStyleSheet(kStyleSheet);

    m_stack = new QStackedWidget(this);
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(4, 4, 4, 4);
    rootLayout->addWidget(m_stack);

    // ---- Page 0: Main page ----
    m_mainPage = new QWidget;

    // Status/question label
    m_questionLabel = new QLabel("就绪 — 点击语音输入或直接打字提问", m_mainPage);
    m_questionLabel->setObjectName("questionLabel");
    m_questionLabel->setGeometry(8, 8, 785, 36);
    m_questionLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // Text input field
    m_textInput = new QLineEdit(m_mainPage);
    m_textInput->setObjectName("textInput");
    m_textInput->setGeometry(8, 52, 600, 40);
    m_textInput->setPlaceholderText("在此输入问题，然后点击发送……");
    connect(m_textInput, &QLineEdit::returnPressed,
            this, &MainWindow::onSendTextClicked);

    // Send text button
    m_sendTextBtn = new QPushButton("发送", m_mainPage);
    m_sendTextBtn->setObjectName("sendTextBtn");
    m_sendTextBtn->setGeometry(616, 52, 177, 40);
    connect(m_sendTextBtn, &QPushButton::clicked,
            this, &MainWindow::onSendTextClicked);

    // Answer display
    m_answerDisplay = new QTextEdit(m_mainPage);
    m_answerDisplay->setObjectName("answerDisplay");
    m_answerDisplay->setGeometry(8, 100, 785, 270);
    m_answerDisplay->setReadOnly(true);
    m_answerDisplay->setPlaceholderText("等待服务器回应……");

    // Voice input button
    m_voiceBtn = new QPushButton("语音输入", m_mainPage);
    m_voiceBtn->setObjectName("voiceBtn");
    m_voiceBtn->setGeometry(8, 384, 250, 80);

    // Semantic understanding button
    m_semanticBtn = new QPushButton("语义理解", m_mainPage);
    m_semanticBtn->setObjectName("semanticBtn");
    m_semanticBtn->setGeometry(274, 384, 250, 80);

    // History button
    m_historyBtn = new QPushButton("历史记录", m_mainPage);
    m_historyBtn->setObjectName("historyBtn");
    m_historyBtn->setGeometry(540, 384, 253, 80);

    m_stack->addWidget(m_mainPage);   // index 0

    // ---- Page 1: History page ----
    m_historyPage = new HistoryPage(m_model);
    m_stack->addWidget(m_historyPage); // index 1

    // ---- Connections ----
    connect(m_voiceBtn, &QPushButton::clicked,
            this, &MainWindow::onVoiceInputClicked);
    connect(m_recorder, &AudioRecorder::recordingFinished,
            this, &MainWindow::onRecordingFinished);
    connect(m_recorder, &AudioRecorder::recordingError,
            this, &MainWindow::onRecordingError);

    // Network (cross-thread, auto queued)
    connect(m_networkClient, &NetworkClient::connected,
            this, &MainWindow::onNetworkConnected);
    connect(m_networkClient, &NetworkClient::disconnected,
            this, &MainWindow::onNetworkDisconnected);
    connect(m_networkClient, &NetworkClient::connectionError,
            this, &MainWindow::onNetworkError);
    connect(m_networkClient, &NetworkClient::messageReceived,
            this, &MainWindow::onMessageReceived);

    connect(m_semanticBtn, &QPushButton::clicked,
            this, &MainWindow::onSemanticClicked);
    connect(m_historyBtn, &QPushButton::clicked,
            this, &MainWindow::onHistoryClicked);

    connect(m_historyPage, &HistoryPage::returnToMain,
            this, &MainWindow::onReturnFromHistory);
}

MainWindow::~MainWindow() {}

void MainWindow::startNetwork(const QString& host, quint16 port)
{
    QMetaObject::invokeMethod(m_networkClient, "connectToServer",
        Qt::QueuedConnection,
        Q_ARG(QString, host),
        Q_ARG(quint16, port));
}

// --------------- Slots ---------------

void MainWindow::onSendTextClicked()
{
    QString text = m_textInput->text().trimmed();
    if (text.isEmpty()) {
        m_questionLabel->setText("请输入问题！");
        return;
    }
    m_textInput->clear();
    m_currentQuestion = text;
    m_questionLabel->setText(text);
    sendChatRequest(text);
}

void MainWindow::onVoiceInputClicked()
{
    if (m_recordingInProgress) return;
    m_recordingInProgress = true;
    m_questionLabel->setText("正在进行语音识别……");
    m_recorder->startRecording();
}

void MainWindow::onRecordingFinished(const QByteArray& wavData)
{
    m_recordingInProgress = false;

    Protocol::VoiceRequestMessage msg;
    msg.type      = Protocol::MessageType::VoiceRequest;
    msg.requestId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    msg.audioData = wavData;

    QJsonObject json = Protocol::serialize(msg);
    QMetaObject::invokeMethod(m_networkClient, "sendJsonMessage",
        Qt::QueuedConnection, Q_ARG(QJsonObject, json));
}

void MainWindow::onRecordingError(const QString& error)
{
    m_recordingInProgress = false;
    m_questionLabel->setText("录音失败: " + error + " — 请在下方输入框打字提问");
}

void MainWindow::onSemanticClicked()
{
    if (m_currentQuestion.isEmpty()) {
        m_questionLabel->setText("请先语音输入或打字提问！");
        return;
    }

    m_answerDisplay->setText("正在进行语义理解……");
    sendChatRequest(m_currentQuestion);
}

void MainWindow::onHistoryClicked()
{
    m_historyPage->reloadEntries();
    m_stack->setCurrentIndex(1);
}

void MainWindow::onReturnFromHistory()
{
    ChatEntry last = m_model->getLastEntry();
    if (last.id >= 0) {
        m_questionLabel->setText(last.question);
        m_currentQuestion = last.question;
        m_answerDisplay->setPlainText(last.answer);
    } else {
        m_questionLabel->setText("就绪 — 点击语音输入或直接打字提问");
        m_answerDisplay->clear();
        m_currentQuestion.clear();
    }
    m_stack->setCurrentIndex(0);
}

void MainWindow::sendChatRequest(const QString& question)
{
    Protocol::ChatRequestMessage msg;
    msg.type      = Protocol::MessageType::ChatRequest;
    msg.requestId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    msg.question  = question;

    QJsonObject json = Protocol::serialize(msg);
    QMetaObject::invokeMethod(m_networkClient, "sendJsonMessage",
        Qt::QueuedConnection, Q_ARG(QJsonObject, json));
}

void MainWindow::onNetworkConnected()
{
    setStatus("已连接服务器");
}

void MainWindow::onNetworkDisconnected()
{
    setStatus("与服务器断开连接");
}

void MainWindow::onNetworkError(const QString& error)
{
    setStatus("连接错误: " + error);
}

void MainWindow::onMessageReceived(const QJsonObject& message)
{
    QString type = message["type"].toString();

    if (type == "VoiceResponse") {
        handleVoiceResponse(message);
    } else if (type == "ChatResponse") {
        handleChatResponse(message);
    } else if (type == "ErrorResponse") {
        handleErrorResponse(message);
    } else {
        qWarning() << "Unknown message type:" << type;
    }
}

// --------------- Message Handlers ---------------

void MainWindow::handleVoiceResponse(const QJsonObject& msg)
{
    bool success = msg["success"].toBool();
    QString text = msg["recognized_text"].toString();

    if (success && !text.isEmpty()) {
        m_currentQuestion = text;
        m_questionLabel->setText(text);
    } else {
        m_questionLabel->setText("未识别到语音，请在下方输入框打字提问！");
    }
}

void MainWindow::handleChatResponse(const QJsonObject& msg)
{
    bool success = msg["success"].toBool();
    QString answer = msg["answer"].toString();

    if (success && !answer.isEmpty()) {
        m_answerDisplay->setPlainText(answer);
        m_model->addEntry(m_currentQuestion, answer);
    } else {
        m_answerDisplay->setPlainText("AI 回答失败: " + msg["error_message"].toString());
    }
}

void MainWindow::handleErrorResponse(const QJsonObject& msg)
{
    int code = msg["error_code"].toInt();
    QString errMsg = msg["error_message"].toString();
    m_answerDisplay->setPlainText(
        QString("错误 [%1]: %2").arg(code).arg(errMsg));
}

void MainWindow::setStatus(const QString& text)
{
    qDebug() << "Status:" << text;
}
