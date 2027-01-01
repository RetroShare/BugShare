/*******************************************************************************
 * BugShareIssueDialog.h                                                       *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QDialog>
#include <QList>
#include <retroshare/rsids.h>
#include <set>
#include "BugShareIssue.h"
namespace Ui { class BugShareIssueDialog; }
class BugShareIssueDialog : public QDialog
{
    Q_OBJECT
public:
    explicit BugShareIssueDialog(const QString& projectKey, const QList<BugShareIssue>& epics, const std::set<RsGxsId>& circleMembers, QWidget* parent = nullptr);
    // Fills in the fields that the user can change, except for the reporter
    void setIssue(const BugShareIssue& issue);
    BugShareIssue issue() const;
private:
    void updateSize();
    Ui::BugShareIssueDialog* mUi;
    QString mProjectKey;
};
