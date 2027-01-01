/*******************************************************************************
 * BugShareActivityView.h                                                      *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QHash>
#include <QJsonArray>
#include <QWidget>
#include <retroshare/rsids.h>
#include "BugShareIssue.h"
#include "BugShareRepositories.h"
class GxsIdChooser;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;
class QTabBar;
class QVBoxLayout;

// Shows the comments and the history of the open issue below the list of issues, and lets the user write a comment or edit the own ones
class BugShareActivityView : public QWidget
{
    Q_OBJECT
public:
    explicit BugShareActivityView(QWidget* parent = nullptr);
    // A comment that is not sent yet is kept for every issue. Without a preferred author the last one stays selected.
    void setIssue(const BugShareIssue& issue, const RsGxsId& preferredAuthor);
    // Commits of RetroGit that mention the issue. Without any there is no tab for them.
    void setCommits(const QList<BugShareRepositories::Commit>& commits);
    // GXS message of the issue, empty until it is published
    QString issueId() const;
    QString comment() const;
    void setComment(const QString& text);
    RsGxsId author() const;
    // The comment that is edited instead of writing a new one. While it is edited, comment() is its new text.
    bool isEditing() const;
    BugShareActivity editedComment() const;
    void startEditing(const BugShareActivity& comment);
    // Shows the new comment again that was not sent before
    void stopEditing();
    // Text that would be lost
    bool hasUnsentText() const;
signals:
    void commentRequested();
    void commitClicked(const QString& hash);
private:
    enum Tab { TabComments, TabHistory, TabCommits };
    struct Draft
    {
        QString text;
        bool editing = false;
        BugShareActivity edited;
        QString newComment; // While another comment is edited
    };

    void showEditorArea();
    static QString issueName(const BugShareIssue& issue);
    void showEditor();
    void updateSend();
    void showActivities();
    void showCommits();
    void clearList();
    void addShowOlder();
    QWidget* createRow(const BugShareActivity& activity);
    QWidget* createCommitRow(const BugShareRepositories::Commit& commit);
    void updateIdentity(const QString& id);

    BugShareIssue mIssue;
    QList<BugShareRepositories::Commit> mCommits;
    Draft mDraft; // Of the open issue, its text is in mComment
    QHash<QString, Draft> mDrafts; // Comments that are not sent, by issue
    int mLimit;
    bool mAuthorsLoaded = false;
    QTabBar* mTabs;
    QWidget* mEditor;
    QPlainTextEdit* mComment;
    GxsIdChooser* mAuthor;
    QLabel* mEditing;
    QPushButton* mCancel;
    QPushButton* mSend;
    QScrollArea* mListArea;
    QWidget* mList;
    QVBoxLayout* mListLayout;
    QJsonArray mShown; // To leave the rows alone if nothing changed
};
