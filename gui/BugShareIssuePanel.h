/*******************************************************************************
 * BugShareIssuePanel.h                                                        *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QList>
#include <QWidget>
#include <retroshare/rsids.h>
#include <set>
#include "BugShareIssue.h"
class QComboBox;
namespace Ui { class BugShareIssuePanel; }

// Shows one bug beside the Issues list or the Board and lets the user edit, delete or hide it
class BugShareIssuePanel : public QWidget
{
    Q_OBJECT
public:
    explicit BugShareIssuePanel(QWidget* parent = nullptr);
    ~BugShareIssuePanel() override;
    // Epics the issue can belong to. Call this before setIssue().
    void setEpics(const QList<BugShareIssue>& epics);
    // Limits the assignees if there are members. Call this before setIssue().
    void setCircleMembers(const std::set<RsGxsId>& members);
    void setIssue(const BugShareIssue& issue);
    // The issue as setIssue() got it, without the edits in the form
    BugShareIssue originalIssue() const;
    // In a window of its own the window has the close button
    void hideCloseButton();
    // A hidden issue cannot be edited. canDelete is also the right to hide and unhide.
    void setPermissions(bool canEdit, bool canDelete);
    BugShareIssue issue() const;
    bool isModified() const;
signals:
    void saveRequested();
    void deleteRequested();
    void unhideRequested();
    void closeRequested();
private slots:
    void updateButtons();
    void updateReporter();
private:
    static void selectValue(QComboBox* combo, const QString& value);
    Ui::BugShareIssuePanel* mUi;
    BugShareIssue mIssue;
    bool mCanEdit = true;
    QJsonObject mShown; // The form as setIssue() filled it, to detect edits
};
