/*******************************************************************************
 * BugShareIssueWindow.h                                                       *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QWidget>
#include <functional>
class BugShareActivityView;
class BugShareIssuePanel;

// Shows one issue with its comments and history in a window of its own. BugSharePage fills it and handles its signals.
class BugShareIssueWindow : public QWidget
{
    Q_OBJECT
public:
    // save returns false if the changes could not be saved
    explicit BugShareIssueWindow(const std::function<bool()>& save);
    BugShareIssuePanel* panel() const;
    BugShareActivityView* activityView() const;
    // Closes the window without a question about unsaved changes. An open message box of the window is closed first.
    void discard();
signals:
    void activated();
protected:
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;
private:
    bool canClose();

    std::function<bool()> mSave;
    BugShareIssuePanel* mPanel;
    BugShareActivityView* mActivity;
    bool mDiscard = false;
};
