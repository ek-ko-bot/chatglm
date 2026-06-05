#pragma once

#include <QWidget>

class QStackedWidget;
class QLabel;
class QTextEdit;
class QLineEdit;
class QPushButton;
class QThread;
class ChatHistoryModel;
class NetworkClient;
class AudioRecorder;
class HistoryPage;

class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(ChatHistoryModel* model,
                        NetworkClient* networkClient,
                        QThread* networkThread,
                        AudioRecorder* recorder,
                        QWidget* parent = nullptr);
    ~MainWindow() override;

    void startNetwork(const QString& host, quint16 port);

private slots:
    void onVoiceInputClicked();
    void onSendTextClicked();
    void onSemanticClicked();
    void onHistoryClicked();
    void onReturnFromHistory();
    void onRecordingFinished(const QByteArray& wavData);
    void onRecordingError(const QString& error);
    void onNetworkConnected();
    void onNetworkDisconnected();
    void onNetworkError(const QString& error);
    void onMessageReceived(const QJsonObject& message);

private:
    void handleVoiceResponse(const QJsonObject& msg);
    void handleChatResponse(const QJsonObject& msg);
    void handleErrorResponse(const QJsonObject& msg);
    void sendChatRequest(const QString& question);
    void setStatus(const QString& text);

    // UI
    QStackedWidget* m_stack;

    // Page 0: main
    QWidget*     m_mainPage;
    QLabel*      m_questionLabel;
    QTextEdit*   m_answerDisplay;
    QLineEdit*   m_textInput;
    QPushButton* m_sendTextBtn;
    QPushButton* m_voiceBtn;
    QPushButton* m_semanticBtn;
    QPushButton* m_historyBtn;

    // Page 1: history
    HistoryPage* m_historyPage;

    // Services
    ChatHistoryModel* m_model;
    NetworkClient*    m_networkClient;
    QThread*          m_networkThread;
    AudioRecorder*    m_recorder;

    // State
    QString m_currentQuestion;
    bool    m_recordingInProgress = false;
};
