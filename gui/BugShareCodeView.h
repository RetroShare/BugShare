/*******************************************************************************
 * BugShareCodeView.h                                                          *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QHash>
#include <QWidget>
#include <functional>
#include "BugShareRepositories.h"
class BugShareCommitGraph;
class QCheckBox;
class QComboBox;
class QLabel;
class QMenu;
class QPoint;
class QPushButton;
class QTableWidget;

// Shows the commits of the RetroGit repository that belongs to the project, and the issues they mention
class BugShareCodeView : public QWidget
{
    Q_OBJECT
public:
    explicit BugShareCodeView(QWidget* parent = nullptr);
    // Another repository can not be chosen while the last choice is published
    void setRepositories(const BugShareRepositories& repositories, const rsbugshare::BugShareProject& project, bool publishing);
    // Actions for a commit. open shows it in RetroGit.
    static QMenu* createCommitMenu(const BugShareRepositories::Commit& commit, QWidget* parent, const std::function<void()>& open);
    // summaries has the issues of the project by key. The filter is a text to search for.
    void setCommits(const QString& repositoryId, const QString& projectKey, const BugShareRepositories::Commits& commits, const QHash<QString, QString>& summaries, const QString& filter);
signals:
    void repositoryChosen(const QString& choice);
    // The hash is empty to open only the repository
    void openRequested(const QString& repositoryId, const QString& hash);
    void issueClicked(const QString& key);
protected:
    void resizeEvent(QResizeEvent* event) override;
private:
    void showCommits();
    QWidget* createEmptyView();
    // Shows a message instead of the commits, or the commits if there is no title. The button is the one below the message.
    void showEmpty(const QString& title, const QString& text = QString(), QPushButton* button = nullptr);
    void showGraph(bool shown);
    void clickCell(int row, int column);
    void showMenu(const QPoint& position);
    void addIssues(QMenu* menu, int row, const QString& format);

    QComboBox* mRepository;
    QPushButton* mOpen;
    QPushButton* mShare;
    QCheckBox* mOnlyIssues;
    QTableWidget* mTable;
    BugShareCommitGraph* mGraph;
    bool mFittingGraph = false; // The width is set by the program and not by the user
    bool mInstalled = false; // RetroGit is there
    bool mLoaded = false;
    bool mOwner = false; // Only the project owner gets instructions for setting up the repository
    QLabel* mMessage;
    QWidget* mEmptyView;
    QLabel* mEmptyLogo;
    QLabel* mEmptyTitle;
    QLabel* mEmptyText;
    QPushButton* mEmptyOpen;
    QPushButton* mInstall;
    QWidget* mBar;
    QString mRepositoryId;
    QString mMissingId; // Repository of the project that RetroGit does not have, or that is not subscribed
    QString mNoRepositoryTitle;
    QString mNoRepositoryText;
    QString mProjectKey;
    BugShareRepositories::Commits mCommits;
    QHash<QString, QString> mSummaries;
    QString mFilter;
};
