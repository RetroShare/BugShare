/*******************************************************************************
 * BugShareIssuePanel.h                                                        *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QWidget>
#include "BugShareIssue.h"
class QComboBox;
namespace Ui { class BugShareIssuePanel; }

// Shows one bug beside the Issues list and lets the user edit or delete it
class BugShareIssuePanel : public QWidget
{
    Q_OBJECT
public:
    explicit BugShareIssuePanel(QWidget* parent = nullptr);
    ~BugShareIssuePanel() override;
    void setIssue(const BugShareIssue& issue);
    BugShareIssue issue() const;
    bool isModified() const;
signals:
    void saveRequested();
    void deleteRequested();
    void closeRequested();
private slots:
    void updateButtons();
    void updateReporter();
private:
    static void selectValue(QComboBox* combo, const QString& value);
    Ui::BugShareIssuePanel* mUi;
    BugShareIssue mIssue;
    QJsonObject mShown; // The form as setIssue() filled it, to detect edits
};
