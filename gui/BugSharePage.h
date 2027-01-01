/*******************************************************************************
 * BugSharePage.h                                                              *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#ifndef RETROSHARE_BUGSHARE_PAGE_H
#define RETROSHARE_BUGSHARE_PAGE_H

#include <retroshare-gui/mainpage.h>
#include <QHash>
#include <QList>
#include <QSet>
#include <QVariantList>
#include <map>
#include <string>
#include <QPointer>
#include "BugShareIssue.h"
#include "BugShareStore.h"
#include "BugShareNoticeBar.h"
#include "interface/rsBugShare.h"

class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QTableWidget;
class QToolButton;
class QVBoxLayout;
class BugShareActivityView;
class BugShareBoard;
class BugShareCodeView;
class BugShareExchange;
class BugShareIssueDialog;
class BugShareIssuePanel;
class BugShareIssueWindow;
class BugShareLink;
class BugShareNavigationItem;
class BugShareNavigationLabel;
class BugShareProjectTile;
class BugShareRepositories;
class BugShareTimeline;

class BugSharePage : public MainPage
{
	Q_OBJECT
public:
	explicit BugSharePage(QWidget *parent = nullptr);
    ~BugSharePage() override;
    UserNotify* createUserNotify(QObject* parent) override;
    // Issues that are new or changed and not seen yet, in all projects
    int unreadCount() const;
    // For other plugins, see BugShareLink
    QVariantList issuesIn(const QString& repositoryId, const QString& text) const;
    bool openIssueOf(const QString& repositoryId, const QString& key);
signals:
    void unreadChanged();
protected:
    void showEvent(QShowEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* object, QEvent* event) override;
private slots:
    void createProject();
    void editProject();
    void closeProject();
    void newIssue();
    void showIssueMenu(const QPoint& position);
    void openNotice(const QString& projectId, const QString& issueId);
    void showFileProblems();
    bool saveIssue();
    void closeIssue();
    void selectionChanged();
    void moveIssue(const QString& key, const QString& status);
    void scheduleIssue(const QString& key, const QDate& startDate, const QDate& dueDate);
    void refresh();
    void updateIdentity(const QString& id);
    void showLoaded(const QList<rsbugshare::BugShareProject>& projects, const QList<BugShareIssue>& issues);
    void shareLabelColors();
    void unsubscribeProject();
    void showRepositories();
    void editSettings();
private:
    enum View { ViewTimeline, ViewBoard, ViewIssues, ViewCode };

    QWidget* createNavigation();
    QWidget* createContent();
    void createTable();
    void createColumnMenu();
    void restoreColumnWidths();
    void saveColumnWidth(int column, int oldWidth, int width);
    void restoreColumnOrder();
    void saveColumnOrder();
    void saveSorting(int column, Qt::SortOrder order);
    void showProjectButtons();
    void showProjectHeader();
    void showOtherProjects(const QList<rsbugshare::BugShareProject>& projects);
    int indexOfProject(const QString& projectId) const;
    void selectActiveProject();
    void showUnread();
    void markOpenIssueRead();
    void markIssueRead(const BugShareIssue& issue);
    void markAllRead();
    void shareProject(int index);
    // Adds the chosen colors of the labels that the project uses. Returns false if it has all of them already.
    bool addLabelColors(rsbugshare::BugShareProject& project) const;
    void shareNewLabelColors(int index);
    void publishIssues();
    void showPublishProblems();
    void publishChange(const BugShareIssue& before, const BugShareIssue& after);
    // view is the one the comment was written in
    void publishComment(const BugShareIssue& issue, const BugShareActivity& comment, BugShareActivityView* view = nullptr);
    void publishEditedComment(const BugShareIssue& issue, const BugShareActivity& previous, const BugShareActivity& comment, BugShareActivityView* view);
    void publishFields(const BugShareIssue& issue, const RsGxsId& author, const std::map<std::string, std::string>& fields);
    RsGxsId reporterFor(const BugShareIssue& issue) const;
    RsGxsId editorFor(const BugShareIssue& issue, bool deletes = false) const;
    int projectOf(const BugShareIssue& issue) const;
    bool findCurrent(const BugShareIssue& version, BugShareIssue& issue) const;
    RsGxsId authorFor(const BugShareIssue& issue) const;
    void collectNotices(const QList<BugShareIssue>& issues);
    void removeNotices(const QString& projectId, const QString& issueId = QString());
    // Shows the commits that mention the issue
    void showCommitsOf(const BugShareIssue& issue, BugShareActivityView* view);
    void openCommit(const BugShareIssue& issue, const QString& hash);
    void showCode(const QString& filter);
    void showCodeButton();
    void chooseRepository(const QString& choice);
    void openProject(int index);
    void showView(View view);
    void switchIssue(const QString& key);
    void openIssue(const QString& key);
    // These work on an issue of any project. The parent is for the messages.
    bool changeIssue(const BugShareIssue& before, const BugShareIssue& after, QWidget* parent);
    // Hides the issue if it is shared
    void deleteIssue(const BugShareIssue& version, QWidget* parent);
    void unhideIssue(const BugShareIssue& version);
    bool isHiddenIssueOpen() const;
    // Adds the comment in the view, or saves the one that is edited there
    void addComment(BugShareActivityView* view, const BugShareIssue& version);
    void showChange();
    void openWindow(const BugShareIssue& version);
    void showInWindow(BugShareIssueWindow* window, const BugShareIssue& issue);
    bool saveWindow(BugShareIssueWindow* window);
    void updateWindows(bool changedByOthers = false);
    bool leaveIssue();
    void createIssue(BugShareIssueDialog& dialog);
    void keepDeletedIssue(const BugShareIssue& edited);
    void selectRow(const QString& key);
    void fillTable(const QList<BugShareIssue>& issues);
    QString activeProjectKey() const;
    QList<BugShareIssue> activeEpics() const;
    QList<BugShareIssue> epicsOf(const QString& projectId, const QString& projectKey) const;
    void loadProjects();
    bool saveProjects(QString* error = nullptr) const;

    BugShareStore mStore;
    BugShareExchange* mExchange = nullptr;
    BugShareRepositories* mRepositories = nullptr;
    QPointer<BugShareLink> mLink; // Belongs to the application
    bool mPublishingIssue = false;
    bool mLoadedOnce = false;
    bool mShowHidden = false; // Hidden issues are in the Issues list
    QSet<QString> mPublishingProjects; // Keys
    QSet<QString> mChangedProjects; // Keys of those that were changed while they were being published
    QSet<QString> mSkippedIssues; // Issues that could not be published, by issueName()
    QStringList mPublishProblems; // Not shown yet
    QList<rsbugshare::BugShareProject> mProjects;
    QList<BugShareNavigationItem*> mProjectButtons; // Same order as mProjects
    QHash<QString, QSet<QString>> mUnread; // IDs of the unread issues by project ID
    QList<BugShareNoticeBar::Notice> mNotices; // Newest first
    QSet<QString> mNoticed; // Messages that were already in the bar
    int mActiveProject = -1;
    View mView = ViewIssues;
    QString mSelectedKey;

    QVBoxLayout* mProjectListLayout = nullptr;
    QVBoxLayout* mOtherProjectsLayout = nullptr;
    QScrollArea* mOtherProjectsArea = nullptr;
    QWidget* mProjectList = nullptr;
    QWidget* mProjectNavigation = nullptr;
    BugShareNavigationItem* mBack = nullptr;
    BugShareNavigationItem* mIssuesItem = nullptr;
    BugShareProjectTile* mProjectTile = nullptr;
    BugShareNavigationLabel* mProjectName = nullptr;
    BugShareNavigationLabel* mProjectInfo = nullptr;
    QToolButton* mEditProject = nullptr;
    QWidget* mDevelopment = nullptr;
    QWidget* mSubscription = nullptr;
    QButtonGroup* mViewButtons = nullptr;
    QLabel* mViewTitle = nullptr;
    QLineEdit* mFilter = nullptr;
    QPushButton* mColumns = nullptr;
    QPushButton* mMarkAllRead = nullptr;
    QPushButton* mNewIssue = nullptr;
    QWidget* mEmptyView = nullptr;
    QWidget* mProjectView = nullptr;
    QStackedWidget* mViews = nullptr;
    QTableWidget* mTable = nullptr;
    BugShareBoard* mBoard = nullptr;
    BugShareTimeline* mTimeline = nullptr;
    BugShareCodeView* mCode = nullptr;
    QScrollArea* mPanelArea = nullptr;
    BugShareIssuePanel* mPanel = nullptr;
    BugShareActivityView* mActivity = nullptr;
    BugShareNoticeBar* mNoticeBar = nullptr;
    QList<QPointer<BugShareIssueWindow>> mWindows; // Closed ones are null
};

#endif
