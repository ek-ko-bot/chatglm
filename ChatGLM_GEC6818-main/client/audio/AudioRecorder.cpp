#include "AudioRecorder.h"
#include <QProcess>
#include <QFile>
#include <QDateTime>
#include <QDebug>

AudioRecorder::AudioRecorder(QObject* parent)
    : QObject(parent)
{
}

AudioRecorder::~AudioRecorder()
{
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_process->kill();
        m_process->waitForFinished(1000);
    }
}

void AudioRecorder::startRecording()
{
    if (m_process && m_process->state() != QProcess::NotRunning) {
        emit recordingError("Already recording");
        return;
    }

    m_filePath = "/tmp/voice_input_" +
        QString::number(QDateTime::currentMSecsSinceEpoch()) + ".wav";

    if (!m_process) {
        m_process = new QProcess(this);
        connect(m_process,
                QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, &AudioRecorder::onProcessFinished);
    }

    int durationSec = (m_durationMs + 999) / 1000;

    QStringList args;
    args << "-d" << QString::number(durationSec)
         << "-r" << QString::number(m_sampleRate)
         << "-c" << "1"
         << "-f" << "S16_LE"
         << "-t" << "wav"
         << m_filePath;

    qDebug() << "Starting recording:" << args;
    m_process->start("arecord", args);
}

void AudioRecorder::onProcessFinished(int exitCode)
{
    if (exitCode != 0) {
        emit recordingError("arecord exited with code " + QString::number(exitCode));
        return;
    }

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        emit recordingError("Cannot open recorded file");
        return;
    }

    QByteArray wavData = file.readAll();
    file.close();
    file.remove();  // clean up temp file

    qDebug() << "Recording finished, size:" << wavData.size() << "bytes";
    emit recordingFinished(wavData);
}
