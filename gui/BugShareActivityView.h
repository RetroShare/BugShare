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
class GxsIdChooser;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;
class QTabBar;
class QVBoxLayout;

// Shows the comments and the history of the open issue below the list of issues, and lets the user write a comment
class BugShareActivityView : public QWidget
{
    Q_OBJECT
public:
    explicit BugShareActivityView(QWidget* parent = nullptr);
    // A comment that is not sent yet is kept for every issue. Without a preferred author the last one stays selected.
    void setIssue(const BugShareIssue& issue, const RsGxsId& preferredAuthor);
    // GXS message of the issue, empty until it is published
    QString issueId() const;
    QString comment() const;
    void setComment(const QString& text);
    RsGxsId author() const;
signals:
    void commentRequested();
private:
    enum Tab { TabComments, TabHistory };

    static QString issueName(const BugShareIssue& issue);
    void showActivities();
    QWidget* createRow(const BugShareActivity& activity);
    void updateIdentity(const QString& id);

    BugShareIssue mIssue;
    QHash<QString, QString> mDrafts; // Comments that are not sent, by issue
    int mLimit;
    bool mAuthorsLoaded = false;
    QTabBar* mTabs;
    QWidget* mEditor;
    QPlainTextEdit* mComment;
    GxsIdChooser* mAuthor;
    QPushButton* mSend;
    QScrollArea* mListArea;
    QWidget* mList;
    QVBoxLayout* mListLayout;
    QJsonArray mShown; // To leave the rows alone if nothing changed
};
