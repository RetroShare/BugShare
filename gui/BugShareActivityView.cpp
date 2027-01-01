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
#include "BugShareCodeView.h"
#include "BugShareColors.h"
#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTabBar>
#include <QTextEdit>
#include <QTextOption>
#include <QToolButton>
#include <QWheelEvent>
#include <QtMath>
#include <gui/gxs/GxsIdChooser.h>
#include <retroshare/rsidentity.h>

namespace
{
    const int ROWS = 30; // Shown at first and added with every click on "Show older"
    const int AVATAR_SIZE = 22;

    QString displayTime(const QString& time, QLocale::FormatType format)
    {
        return QLocale().toString(QDateTime::fromString(time, Qt::ISODate).toLocalTime(), format);
    }

    bool isOwn(const QString& id)
    {
        return rsIdentity && !id.isEmpty() && rsIdentity->isOwnId(RsGxsId(id.toStdString()));
    }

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
    mEditing = new QLabel(mEditor);
    mEditing->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    mCancel = new QPushButton(tr("Cancel"), mEditor);
    mSend = new QPushButton(mEditor);
    QHBoxLayout* sendLayout = new QHBoxLayout;
    sendLayout->addWidget(mAuthor, 1);
    sendLayout->addWidget(mEditing, 1);
    sendLayout->addWidget(mCancel);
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
        showEditorArea();
        mLimit = ROWS;
        showActivities();
    });
    connect(mComment, &QPlainTextEdit::textChanged, this, &BugShareActivityView::updateSend);
    connect(mCancel, &QPushButton::clicked, this, &BugShareActivityView::stopEditing);
    connect(mSend, &QPushButton::clicked, this, &BugShareActivityView::commentRequested);
    connect(BugShareAvatars::instance(), &BugShareAvatars::loaded, this, &BugShareActivityView::updateIdentity);
    showEditor();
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
        mDraft.text = mComment->toPlainText();
        if (!mIssue.key.isEmpty()) mDrafts.insert(issueName(mIssue), mDraft);
        mDraft = mDrafts.take(issueName(issue));
        showEditor();
        mLimit = ROWS;
        mListArea->verticalScrollBar()->setValue(0);
    }
    mIssue = issue;
    showEditorArea();
    showActivities();
}

// Nobody would see a new comment on a hidden issue
void BugShareActivityView::showEditorArea()
{
    mEditor->setVisible(mTabs->currentIndex() == TabComments && !mIssue.hidden);
}

void BugShareActivityView::setCommits(const QList<BugShareRepositories::Commit>& commits)
{
    mCommits = commits;
    if (commits.isEmpty() && mTabs->count() > TabCommits) mTabs->removeTab(TabCommits);
    else if (!commits.isEmpty() && mTabs->count() <= TabCommits) mTabs->addTab(QString());
    if (!commits.isEmpty()) mTabs->setTabText(TabCommits, tr("Commits (%1)").arg(commits.size()));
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

bool BugShareActivityView::isEditing() const
{
    return mDraft.editing;
}

BugShareActivity BugShareActivityView::editedComment() const
{
    return mDraft.edited;
}

void BugShareActivityView::startEditing(const BugShareActivity& comment)
{
    if (!mDraft.editing) mDraft.newComment = mComment->toPlainText();
    mDraft.editing = true;
    mDraft.edited = comment;
    mDraft.text = comment.comment;
    showEditor();
    mComment->setFocus();
    mComment->moveCursor(QTextCursor::End);
}

void BugShareActivityView::stopEditing()
{
    if (!mDraft.editing) return;
    const QString newComment = mDraft.newComment;
    mDraft = Draft();
    mDraft.text = newComment;
    showEditor();
}

bool BugShareActivityView::hasUnsentText() const
{
    if (!mDraft.editing) return !comment().isEmpty();
    return comment() != mDraft.edited.comment || !mDraft.newComment.trimmed().isEmpty();
}

void BugShareActivityView::updateSend()
{
    mSend->setEnabled(!comment().isEmpty() && !(mDraft.editing && comment() == mDraft.edited.comment));
}

// Fills the editor for a new comment or for the one that is edited
void BugShareActivityView::showEditor()
{
    mAuthor->setVisible(!mDraft.editing);
    mEditing->setVisible(mDraft.editing);
    mCancel->setVisible(mDraft.editing);
    mEditing->setText(mDraft.editing ? tr("Editing your comment of %1").arg(displayTime(mDraft.edited.time, QLocale::ShortFormat)) : QString());
    mSend->setText(mDraft.editing ? tr("Save comment") : tr("Add comment"));
    mComment->setPlainText(mDraft.text);
    updateSend();
}

void BugShareActivityView::showActivities()
{
    if (mTabs->currentIndex() == TabCommits)
    {
        showCommits();
        return;
    }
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

    QJsonArray shown{mTabs->currentIndex(), mLimit, issueName(mIssue), mIssue.hidden};
    for (const BugShareActivity& activity : activities)
    {
        shown.append(activity.toJson());
        shown.append(activity.id); // A comment can be edited as soon as it has one
    }
    if (shown == mShown) return;
    mShown = shown;

    clearList();
    for (const BugShareActivity& activity : activities.mid(0, mLimit)) mListLayout->addWidget(createRow(activity));
    if (activities.isEmpty()) mListLayout->addWidget(new QLabel(tr("No comments yet"), mList));
    if (activities.size() > mLimit) addShowOlder();
}

void BugShareActivityView::showCommits()
{
    QJsonArray shown{mTabs->currentIndex(), mLimit, issueName(mIssue)};
    for (const BugShareRepositories::Commit& commit : mCommits) shown.append(commit.hash);
    if (shown == mShown) return;
    mShown = shown;

    clearList();
    for (const BugShareRepositories::Commit& commit : mCommits.mid(0, mLimit)) mListLayout->addWidget(createCommitRow(commit));
    if (mCommits.size() > mLimit) addShowOlder();
}

void BugShareActivityView::clearList()
{
    while (QLayoutItem* item = mListLayout->takeAt(0))
    {
        if (item->widget())
        {
            item->widget()->hide();
            item->widget()->deleteLater(); // It can be the button that was clicked
        }
        delete item;
    }
}

void BugShareActivityView::addShowOlder()
{
    QPushButton* older = new QPushButton(tr("Show older"), mList);
    connect(older, &QPushButton::clicked, this, [this]()
    {
        mLimit += ROWS;
        showActivities();
    });
    mListLayout->addWidget(older, 0, Qt::AlignLeft);
}

QWidget* BugShareActivityView::createCommitRow(const BugShareRepositories::Commit& commit)
{
    QWidget* row = new QWidget(mList);
    TextView* title = new TextView(commit.title, row);
    title->setContextMenuPolicy(Qt::NoContextMenu); // Uses the one of the row
    const QString dot = QString::fromUtf8(" · ");
    QLabel* details = new QLabel(row);
    details->setTextFormat(Qt::PlainText);
    details->setText(commit.hash.left(8) + dot + commit.author + dot + QLocale().toString(commit.time, QLocale::ShortFormat));
    details->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    QPalette palette = details->palette();
    palette.setColor(QPalette::WindowText, BugShareColors::mix(palette, 60));
    details->setPalette(palette);
    QToolButton* open = new QToolButton(row);
    open->setText(tr("Open in RetroGit"));
    open->setAutoRaise(true);
    const QString hash = commit.hash;
    connect(open, &QToolButton::clicked, this, [this, hash]() { emit commitClicked(hash); });
    row->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(row, &QWidget::customContextMenuRequested, this, [this, row, commit](const QPoint& position)
    {
        BugShareCodeView::createCommitMenu(commit, this, [this, commit]() { emit commitClicked(commit.hash); })->popup(row->mapToGlobal(position));
    });
    QVBoxLayout* texts = new QVBoxLayout;
    texts->setSpacing(2);
    texts->addWidget(title);
    texts->addWidget(details);
    QHBoxLayout* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(texts, 1);
    layout->addWidget(open, 0, Qt::AlignTop);
    return row;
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
    QLabel* time = new QLabel(displayTime(activity.time, QLocale::ShortFormat), row);
    time->setToolTip(displayTime(activity.time, QLocale::LongFormat));
    if (!activity.edited.isEmpty())
    {
        time->setText(tr("%1 (edited)").arg(time->text()));
        time->setToolTip(time->toolTip() + "\n" + tr("Edited: %1").arg(displayTime(activity.edited, QLocale::LongFormat)));
    }
    QPalette palette = time->palette();
    palette.setColor(QPalette::WindowText, BugShareColors::mix(palette, 60));
    time->setPalette(palette);
    TextView* text = new TextView(activity.isComment() ? activity.comment : activity.texts().join("\n"), row);
    const QString details = activity.details();
    if (!details.isEmpty()) text->setToolTip("<p style=\"white-space: pre-wrap\">" + details.toHtmlEscaped() + "</p>");

    QHBoxLayout* header = new QHBoxLayout;
    header->addWidget(name, 1);
    header->addWidget(time);
    // A comment that is still being sent has no ID that the edit could refer to
    if (!mIssue.hidden && activity.isComment() && isOwn(activity.authorId) && (mIssue.id.isEmpty() || !activity.id.isEmpty()))
    {
        QToolButton* edit = new QToolButton(row);
        edit->setText(tr("Edit"));
        edit->setAutoRaise(true);
        connect(edit, &QToolButton::clicked, this, [this, activity]()
        {
            const bool same = isEditing() && mDraft.edited.id == activity.id && mDraft.edited.time == activity.time;
            const bool changed = isEditing() && comment() != mDraft.edited.comment;
            if (same) mComment->setFocus();
            else if (!changed || QMessageBox::question(this, tr("Edit comment"), tr("Discard your changes to the other comment?")) == QMessageBox::Yes) startEditing(activity);
        });
        header->addWidget(edit);
    }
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
