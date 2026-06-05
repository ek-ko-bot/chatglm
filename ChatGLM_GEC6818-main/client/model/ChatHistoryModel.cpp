#include "ChatHistoryModel.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QThread>
#include <QDebug>

ChatHistoryModel::ChatHistoryModel(QObject* parent)
    : QObject(parent)
{
}

ChatHistoryModel::~ChatHistoryModel()
{
    QMutexLocker lock(&m_mutex);
    // Close all connections named with our prefix
    const auto names = QSqlDatabase::connectionNames();
    for (const auto& name : names) {
        if (name.startsWith("chat_history_")) {
            QSqlDatabase::removeDatabase(name);
        }
    }
}

bool ChatHistoryModel::initialize(const QString& dbPath)
{
    m_dbPath = dbPath;
    createTables();
    return true;
}

QSqlDatabase ChatHistoryModel::openConnection() const
{
    const QString connName = QString("chat_history_%1")
        .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()));

    if (QSqlDatabase::contains(connName)) {
        QSqlDatabase db = QSqlDatabase::database(connName);
        if (db.isOpen()) return db;
    }

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connName);
    db.setDatabaseName(m_dbPath);
    if (!db.open()) {
        const_cast<ChatHistoryModel*>(this)->dbError(
            "Failed to open database: " + db.lastError().text());
    }
    return db;
}

void ChatHistoryModel::createTables()
{
    QMutexLocker lock(&m_mutex);
    QSqlDatabase db = openConnection();
    QSqlQuery q(db);

    q.exec(
        "CREATE TABLE IF NOT EXISTS chat_history ("
        "  id          INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  question    TEXT    NOT NULL,"
        "  answer      TEXT    NOT NULL,"
        "  created_at  TEXT    NOT NULL DEFAULT (datetime('now','localtime'))"
        ")"
    );

    if (q.lastError().isValid()) {
        emit dbError("Create table: " + q.lastError().text());
    }

    q.exec(
        "CREATE INDEX IF NOT EXISTS idx_history_created_at "
        "ON chat_history(created_at DESC)"
    );
}

void ChatHistoryModel::addEntry(const QString& question, const QString& answer)
{
    QMutexLocker lock(&m_mutex);
    QSqlDatabase db = openConnection();
    QSqlQuery q(db);
    q.prepare("INSERT INTO chat_history (question, answer) VALUES (?, ?)");
    q.addBindValue(question);
    q.addBindValue(answer);

    if (!q.exec()) {
        emit dbError("Insert failed: " + q.lastError().text());
        return;
    }
    emit entryAdded(q.lastInsertId().toLongLong());
}

QVector<ChatEntry> ChatHistoryModel::getAllEntries() const
{
    QMutexLocker lock(&m_mutex);
    QVector<ChatEntry> entries;
    QSqlDatabase db = openConnection();
    QSqlQuery q(db);
    q.exec("SELECT id, question, answer, created_at "
           "FROM chat_history ORDER BY created_at ASC");

    while (q.next()) {
        ChatEntry e;
        e.id        = q.value(0).toLongLong();
        e.question  = q.value(1).toString();
        e.answer    = q.value(2).toString();
        e.timestamp = QDateTime::fromString(q.value(3).toString(), Qt::ISODate);
        entries.append(e);
    }
    return entries;
}

ChatEntry ChatHistoryModel::getEntryById(qint64 id) const
{
    QMutexLocker lock(&m_mutex);
    QSqlDatabase db = openConnection();
    QSqlQuery q(db);
    q.prepare("SELECT id, question, answer, created_at "
              "FROM chat_history WHERE id = ?");
    q.addBindValue(id);
    q.exec();

    if (q.next()) {
        ChatEntry e;
        e.id        = q.value(0).toLongLong();
        e.question  = q.value(1).toString();
        e.answer    = q.value(2).toString();
        e.timestamp = QDateTime::fromString(q.value(3).toString(), Qt::ISODate);
        return e;
    }
    return ChatEntry{};
}

ChatEntry ChatHistoryModel::getLastEntry() const
{
    QMutexLocker lock(&m_mutex);
    QSqlDatabase db = openConnection();
    QSqlQuery q(db);
    q.exec("SELECT id, question, answer, created_at "
           "FROM chat_history ORDER BY id DESC LIMIT 1");

    if (q.next()) {
        ChatEntry e;
        e.id        = q.value(0).toLongLong();
        e.question  = q.value(1).toString();
        e.answer    = q.value(2).toString();
        e.timestamp = QDateTime::fromString(q.value(3).toString(), Qt::ISODate);
        return e;
    }
    return ChatEntry{};
}

int ChatHistoryModel::entryCount() const
{
    QMutexLocker lock(&m_mutex);
    QSqlDatabase db = openConnection();
    QSqlQuery q(db);
    q.exec("SELECT COUNT(*) FROM chat_history");
    if (q.next())
        return q.value(0).toInt();
    return 0;
}

bool ChatHistoryModel::isEmpty() const
{
    return entryCount() == 0;
}

void ChatHistoryModel::clearHistory()
{
    QMutexLocker lock(&m_mutex);
    QSqlDatabase db = openConnection();
    QSqlQuery q(db);
    q.exec("DELETE FROM chat_history");
    emit historyCleared();
}
