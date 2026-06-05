#pragma once

#include <QWidget>

class QListWidget;
class QListWidgetItem;
class QTextEdit;
class QPushButton;
class ChatHistoryModel;

class HistoryPage : public QWidget {
    Q_OBJECT
public:
    explicit HistoryPage(ChatHistoryModel* model, QWidget* parent = nullptr);

    void reloadEntries();

signals:
    void returnToMain();

private slots:
    void onQuestionClicked(QListWidgetItem* item);
    void onReturnClicked();

private:
    ChatHistoryModel* m_model;

    QListWidget*  m_questionList;
    QTextEdit*    m_answerDisplay;
    QPushButton*  m_returnBtn;
};
