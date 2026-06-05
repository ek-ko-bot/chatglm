#include "HistoryPage.h"
#include "../model/ChatHistoryModel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidget>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>

HistoryPage::HistoryPage(ChatHistoryModel* model, QWidget* parent)
    : QWidget(parent)
    , m_model(model)
{
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);

    // Left panel: question list + return button
    auto* leftPanel = new QVBoxLayout;

    auto* titleLabel = new QLabel("历史记录");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #333; padding: 8px;");

    m_questionList = new QListWidget;
    m_questionList->setMinimumWidth(250);
    m_questionList->setStyleSheet(
        "font-size: 15px; border: 1px solid #DDD; border-radius: 4px;"
        "background-color: #FAFAFA;");

    m_returnBtn = new QPushButton("返    回");
    m_returnBtn->setMinimumHeight(50);
    m_returnBtn->setStyleSheet(
        "font-size: 18px; color: #FFF; background-color: #007AFF;"
        "border: none; border-radius: 6px;");

    leftPanel->addWidget(titleLabel);
    leftPanel->addWidget(m_questionList);
    leftPanel->addWidget(m_returnBtn);

    // Right panel: answer display
    m_answerDisplay = new QTextEdit;
    m_answerDisplay->setReadOnly(true);
    m_answerDisplay->setStyleSheet(
        "font-size: 16px; color: #333; background-color: #FAFAFA;"
        "border: 1px solid #DDD; border-radius: 4px; padding: 8px;");
    m_answerDisplay->setPlaceholderText("暂无历史记录……");

    mainLayout->addLayout(leftPanel, 1);
    mainLayout->addWidget(m_answerDisplay, 2);

    connect(m_questionList, &QListWidget::itemClicked,
            this, &HistoryPage::onQuestionClicked);
    connect(m_returnBtn, &QPushButton::clicked,
            this, &HistoryPage::onReturnClicked);
}

void HistoryPage::reloadEntries()
{
    m_questionList->clear();
    m_answerDisplay->clear();

    QVector<ChatEntry> entries = m_model->getAllEntries();
    if (entries.isEmpty()) {
        m_answerDisplay->setPlaceholderText("暂无历史记录……");
        return;
    }

    for (const auto& e : entries) {
        QString title = e.question.left(30);
        if (e.question.length() > 30) title += "...";

        auto* item = new QListWidgetItem(title);
        item->setData(Qt::UserRole, e.id);
        m_questionList->addItem(item);
    }

    m_questionList->setCurrentRow(m_questionList->count() - 1);
}

void HistoryPage::onQuestionClicked(QListWidgetItem* item)
{
    qint64 id = item->data(Qt::UserRole).toLongLong();
    ChatEntry entry = m_model->getEntryById(id);
    m_answerDisplay->setPlainText(entry.answer);
}

void HistoryPage::onReturnClicked()
{
    emit returnToMain();
}
