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
#include <QList>
#include "BugShareIssue.h"
#include "BugShareStore.h"
#include "interface/rsBugShare.h"

class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QToolButton;
class QVBoxLayout;
class BugShareIssuePanel;

class BugSharePage : public MainPage
{
	Q_OBJECT
public:
	explicit BugSharePage(QWidget *parent = nullptr);
private slots:
    void createProject();
    void editProject();
    void closeProject();
    void newIssue();
    bool saveIssue();
    void deleteIssue();
    void closeIssue();
    void selectionChanged();
    void refresh();
    void updateAssignee(const QString& id);
private:
    enum View { ViewTimeline, ViewBoard, ViewIssues };

    QWidget* createNavigation();
    QWidget* createContent();
    void addProjectButton(const rsbugshare::BugShareProject& project);
    void openProject(int index);
    void showView(View view);
    void openIssue(const QString& key);
    bool leaveIssue();
    void selectRow(const QString& key);
    QString activeProjectKey() const;
    void loadProjects();
    bool saveProjects(QString* error = nullptr) const;

    BugShareStore mStore;
    QList<rsbugshare::BugShareProject> mProjects;
    QList<QToolButton*> mProjectButtons; // Same order as mProjects
    int mActiveProject = -1;
    View mView = ViewIssues;
    QString mSelectedKey;

    QVBoxLayout* mProjectListLayout = nullptr;
    QLabel* mProjectHeader = nullptr;
    QWidget* mProjectActions = nullptr;
    QButtonGroup* mViewButtons = nullptr;
    QLabel* mViewTitle = nullptr;
    QLineEdit* mFilter = nullptr;
    QPushButton* mNewIssue = nullptr;
    QWidget* mEmptyView = nullptr;
    QWidget* mProjectView = nullptr;
    QTableWidget* mTable = nullptr;
    BugShareIssuePanel* mPanel = nullptr;
};

#endif
