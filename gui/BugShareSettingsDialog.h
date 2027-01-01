/*******************************************************************************
 * BugShareSettingsDialog.h                                                    *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QDialog>

class QCheckBox;

// Settings of BugShare on this computer. Add a group box for every new subject.
class BugShareSettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit BugShareSettingsDialog(QWidget* parent = nullptr);
    void accept() override;
    // The saved setting
    static bool showHiddenIssues();
private:
    QCheckBox* mShowHidden;
};
