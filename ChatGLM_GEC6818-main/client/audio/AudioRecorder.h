#pragma once

#include <QObject>
#include <QByteArray>

class QProcess;
class QTimer;

class AudioRecorder : public QObject {
    Q_OBJECT
public:
    explicit AudioRecorder(QObject* parent = nullptr);
    ~AudioRecorder() override;

    void setSampleRate(int rate) { m_sampleRate = rate; }
    void setDuration(int ms)     { m_durationMs = ms; }

public slots:
    void startRecording();

signals:
    void recordingFinished(const QByteArray& wavData);
    void recordingError(const QString& errorMessage);

private slots:
    void onProcessFinished(int exitCode);

private:
    QProcess* m_process    = nullptr;
    int       m_sampleRate = 16000;
    int       m_durationMs = 3000;
    QString   m_filePath;
};
