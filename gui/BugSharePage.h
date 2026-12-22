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
#include <QJsonArray>
#include "BugShareIssue.h"
#include "interface/rsBugShare.h"

class QLineEdit; class QTextEdit; class QComboBox; class QTableWidget;
class BugShareStore;
class QToolButton;
class QLabel;

class BugSharePage : public MainPage
{
	Q_OBJECT
public:
	explicit BugSharePage(QWidget *parent = nullptr);
private slots:
    void newIssue();
    void saveIssue();
    void deleteIssue();
    void refresh();
    void selectIssue(int row, int column);
private:
    BugShareIssue currentIssue() const;
    void loadProjects();
    void saveProjects() const;
    BugShareStore* mStore;
    QString mSelectedKey;
    QLineEdit *mSummary, *mFilter, *mAssignee, *mLabels;
    QTextEdit *mDescription;
    QComboBox *mType, *mPriority, *mStatus;
    QTableWidget *mTable;
    QList<rsbugshare::BugShareProject> mProjects;
    QString mActiveProjectKey;
    QToolButton* mExpandedProject = nullptr;
    QList<QToolButton*> mExpandedProjectItems;
    QLabel* mProjectHeader = nullptr;
    QLabel* mViewTitle = nullptr;
    QWidget* mEmptyView = nullptr;
    QToolButton* mBackToProjects = nullptr;
    QToolButton* mEditProject = nullptr;
};

#endif
