#pragma once

#include <QObject>
#include <QVector>
#include <QMutex>
#include <QDateTime>
#include <QSqlDatabase>

struct ChatEntry {
    qint64    id = -1;
    QString   question;
    QString   answer;
    QDateTime timestamp;
};

class ChatHistoryModel : public QObject {
    Q_OBJECT
public:
    explicit ChatHistoryModel(QObject* parent = nullptr);
    ~ChatHistoryModel() override;

    bool initialize(const QString& dbPath);

    void addEntry(const QString& question, const QString& answer);
    QVector<ChatEntry> getAllEntries() const;
    ChatEntry getEntryById(qint64 id) const;
    ChatEntry getLastEntry() const;
    int  entryCount() const;
    bool isEmpty() const;
    void clearHistory();

signals:
    void entryAdded(qint64 id);
    void historyCleared();
    void dbError(const QString& errorMsg);

private:
    void createTables();
    QSqlDatabase openConnection() const;

    mutable QMutex m_mutex;
    QString m_dbPath;
};
