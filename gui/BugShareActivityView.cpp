/*******************************************************************************
 * BugShareActivityView.cpp                                                    *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareActivityView.h"
#include "BugShareAvatars.h"
#include "BugShareColors.h"
#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTabBar>
#include <QTextEdit>
#include <QTextOption>
#include <QWheelEvent>
#include <QtMath>
#include <gui/gxs/GxsIdChooser.h>

namespace
{
    const int ROWS = 30; // Shown at first and added with every click on "Show older"
    const int AVATAR_SIZE = 22;

    // Text that can be selected and copied, as high as its content. Unlike a label it also wraps long words such as links.
    class TextView : public QTextEdit
    {
    public:
        TextView(const QString& text, QWidget* parent) : QTextEdit(parent)
        {
            setReadOnly(true);
            setFocusPolicy(Qt::ClickFocus);
            setFrameShape(QFrame::NoFrame);
            setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
            setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            setStyleSheet("QTextEdit { border: none; background: transparent; padding: 0; margin: 0; }");
            document()->setDocumentMargin(0);
            setPlainText(text);
            setFixedHeight(fontMetrics().lineSpacing());
        }
    protected:
        void resizeEvent(QResizeEvent* event) override
        {
            QTextEdit::resizeEvent(event);
            setFixedHeight(qCeil(document()->size().height()) + height() - viewport()->height());
        }
        void wheelEvent(QWheelEvent* event) override
        {
            event->ignore(); // Scrolls the list
        }
    };
}

BugShareActivityView::BugShareActivityView(QWidget* parent) : QWidget(parent), mLimit(ROWS)
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 6, 0, 0);
    mTabs = new QTabBar(this);
    mTabs->setExpanding(false);
    mTabs->addTab(tr("Comments"));
    mTabs->addTab(tr("History"));
    layout->addWidget(mTabs);

    mEditor = new QWidget(this);
    QVBoxLayout* editorLayout = new QVBoxLayout(mEditor);
    editorLayout->setContentsMargins(0, 0, 0, 0);
    mComment = new QPlainTextEdit(mEditor);
    mComment->setPlaceholderText(tr("Type your comment here..."));
    mComment->setTabChangesFocus(true);
    mComment->setFixedHeight(mComment->fontMetrics().lineSpacing() * 2 + 14);
    mAuthor = new GxsIdChooser(mEditor);
    mAuthor->setToolTip(tr("Identity that writes the comment"));
    mAuthor->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    mAuthor->setMinimumContentsLength(8);
    mSend = new QPushButton(tr("Add comment"), mEditor);
    mSend->setEnabled(false);
    QHBoxLayout* sendLayout = new QHBoxLayout;
    sendLayout->addWidget(mAuthor, 1);
    sendLayout->addWidget(mSend);
    editorLayout->addWidget(mComment);
    editorLayout->addLayout(sendLayout);
    layout->addWidget(mEditor);

    mListArea = new QScrollArea(this);
    mListArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mListArea->setWidgetResizable(true);
    mListArea->setMinimumHeight(50);
    // Some styles give every scroll area a border
    mListArea->setFrameShape(QFrame::NoFrame);
    mListArea->setObjectName("bugshareActivities");
    mListArea->setStyleSheet("QScrollArea#bugshareActivities { border: none; padding: 0; margin: 0; }");
    mList = new QWidget(mListArea);
    mListLayout = new QVBoxLayout(mList);
    mListLayout->setContentsMargins(0, 4, 6, 4);
    mListLayout->setSpacing(10);
    mListLayout->setAlignment(Qt::AlignTop);
    mListArea->setWidget(mList);
    layout->addWidget(mListArea, 1);

    connect(mTabs, &QTabBar::currentChanged, this, [this]()
    {
        mEditor->setVisible(mTabs->currentIndex() == TabComments);
        mLimit = ROWS;
        showActivities();
    });
    connect(mComment, &QPlainTextEdit::textChanged, this, [this]() { mSend->setEnabled(!comment().isEmpty()); });
    connect(mSend, &QPushButton::clicked, this, &BugShareActivityView::commentRequested);
    connect(BugShareAvatars::instance(), &BugShareAvatars::loaded, this, &BugShareActivityView::updateIdentity);
}

QString BugShareActivityView::issueName(const BugShareIssue& issue)
{
    return issue.projectId + "/" + issue.key;
}

void BugShareActivityView::setIssue(const BugShareIssue& issue, const RsGxsId& preferredAuthor)
{
    const bool same = issueName(issue) == issueName(mIssue) || (!issue.id.isEmpty() && issue.id == mIssue.id);
    if (!mAuthorsLoaded) mAuthor->loadIds(IDCHOOSER_ID_REQUIRED, preferredAuthor);
    else if (!same && !preferredAuthor.isNull()) mAuthor->setChosenId(preferredAuthor);
    mAuthorsLoaded = true;
    if (!same)
    {
        if (!mIssue.key.isEmpty()) mDrafts.insert(issueName(mIssue), mComment->toPlainText());
        mComment->setPlainText(mDrafts.take(issueName(issue)));
        mLimit = ROWS;
        mListArea->verticalScrollBar()->setValue(0);
    }
    mIssue = issue;
    showActivities();
}

QString BugShareActivityView::issueId() const
{
    return mIssue.id;
}

QString BugShareActivityView::comment() const
{
    return mComment->toPlainText().trimmed();
}

void BugShareActivityView::setComment(const QString& text)
{
    mComment->setPlainText(text);
}

RsGxsId BugShareActivityView::author() const
{
    RsGxsId id;
    mAuthor->getChosenId(id);
    return id;
}

void BugShareActivityView::showActivities()
{
    const bool comments = mTabs->currentIndex() == TabComments;
    QList<BugShareActivity> activities; // Newest first
    int commentCount = 0;
    if (!comments) activities.append(BugShareActivity::creationOf(mIssue));
    for (const BugShareActivity& activity : mIssue.activities)
    {
        if (activity.isComment()) ++commentCount;
        if (activity.isComment() == comments) activities.prepend(activity);
    }
    mTabs->setTabText(TabComments, commentCount > 0 ? tr("Comments (%1)").arg(commentCount) : tr("Comments"));

    QJsonArray shown{mTabs->currentIndex(), mLimit, issueName(mIssue)};
    for (const BugShareActivity& activity : activities) shown.append(activity.toJson());
    if (shown == mShown) return;
    mShown = shown;

    while (QLayoutItem* item = mListLayout->takeAt(0))
    {
        if (item->widget())
        {
            item->widget()->hide();
            item->widget()->deleteLater(); // It can be the button that was clicked
        }
        delete item;
    }
    for (const BugShareActivity& activity : activities.mid(0, mLimit)) mListLayout->addWidget(createRow(activity));
    if (activities.isEmpty()) mListLayout->addWidget(new QLabel(tr("No comments yet"), mList));
    if (activities.size() > mLimit)
    {
        QPushButton* older = new QPushButton(tr("Show older"), mList);
        connect(older, &QPushButton::clicked, this, [this]()
        {
            mLimit += ROWS;
            showActivities();
        });
        mListLayout->addWidget(older, 0, Qt::AlignLeft);
    }
}

QWidget* BugShareActivityView::createRow(const BugShareActivity& activity)
{
    QWidget* row = new QWidget(mList);
    QLabel* avatar = new QLabel(row);
    avatar->setPixmap(BugShareAvatars::instance()->icon(activity.authorId).pixmap(AVATAR_SIZE, AVATAR_SIZE));
    avatar->setFixedWidth(AVATAR_SIZE);
    QLabel* name = new QLabel(row);
    name->setTextFormat(Qt::PlainText);
    name->setText(activity.authorName());
    name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    QFont font = name->font();
    font.setBold(true);
    name->setFont(font);
    const QDateTime date = QDateTime::fromString(activity.time, Qt::ISODate).toLocalTime();
    QLabel* time = new QLabel(QLocale().toString(date, QLocale::ShortFormat), row);
    time->setToolTip(QLocale().toString(date, QLocale::LongFormat));
    QPalette palette = time->palette();
    palette.setColor(QPalette::WindowText, BugShareColors::mix(palette, 60));
    time->setPalette(palette);
    TextView* text = new TextView(activity.isComment() ? activity.comment : activity.texts().join("\n"), row);
    const QString details = activity.details();
    if (!details.isEmpty()) text->setToolTip("<p style=\"white-space: pre-wrap\">" + details.toHtmlEscaped() + "</p>");

    QHBoxLayout* header = new QHBoxLayout;
    header->addWidget(name, 1);
    header->addWidget(time);
    QVBoxLayout* content = new QVBoxLayout;
    content->setSpacing(2);
    content->addLayout(header);
    content->addWidget(text);
    QHBoxLayout* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(avatar, 0, Qt::AlignTop);
    layout->addLayout(content, 1);
    return row;
}

// Shows the avatar and nickname of an identity that was not loaded yet
void BugShareActivityView::updateIdentity(const QString& id)
{
    bool used = id == mIssue.reporterId;
    for (const BugShareActivity& activity : mIssue.activities)
    {
        used = used || activity.authorId == id;
        for (const BugShareActivity::Change& change : activity.changes) used = used || change.toId == id;
    }
    if (!used) return;
    mShown = QJsonArray();
    showActivities();
}
