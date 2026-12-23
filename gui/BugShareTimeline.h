/*******************************************************************************
 * BugShareTimeline.h                                                          *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QDate>
#include <QList>
#include <QStringList>
#include <QWidget>
#include "BugShareIssue.h"

// Shows the issues as bars on a calendar, with the issues of an epic below the epic. Dragging a
// bar asks for new dates with datesChanged(). The bar moves when the issues are set again.
class BugShareTimeline : public QWidget
{
    Q_OBJECT
public:
    explicit BugShareTimeline(QWidget* parent = nullptr);
    // All issues of the project, because epics show the progress of all their issues, and the
    // keys of those the search found
    void setIssues(const QList<BugShareIssue>& issues, const QStringList& found);
    // Marks the row of the open issue. An empty key marks none.
    void selectIssue(const QString& key);
    void showToday();
signals:
    void issueClicked(const QString& key);
    void datesChanged(const QString& key, const QDate& startDate, const QDate& dueDate);
private:
    class View;
    View* mView = nullptr;
};
