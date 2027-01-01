/*******************************************************************************
 * BugShareSettingsDialog.cpp                                                  *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareSettingsDialog.h"
#include "BugShareSettings.h"
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>

namespace
{
    const char* const SHOW_HIDDEN_SETTING = "bugshare/showHiddenIssues";
}

BugShareSettingsDialog::BugShareSettingsDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("BugShare settings"));
    setMinimumWidth(420);
    QVBoxLayout* layout = new QVBoxLayout(this);

    QGroupBox* issues = new QGroupBox(tr("Issues"), this);
    QVBoxLayout* issuesLayout = new QVBoxLayout(issues);
    mShowHidden = new QCheckBox(tr("Show hidden issues"), issues);
    mShowHidden->setChecked(showHiddenIssues());
    issuesLayout->addWidget(mShowHidden);
    QLabel* info = new QLabel(tr("Issues that were hidden for everyone appear in grey in the Issues list. The project owner and the reporter can unhide them there."), issues);
    info->setWordWrap(true);
    issuesLayout->addWidget(info);
    layout->addWidget(issues);
    layout->addStretch();

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

bool BugShareSettingsDialog::showHiddenIssues()
{
    return BugShareSettings::settings().value(SHOW_HIDDEN_SETTING).toBool();
}

void BugShareSettingsDialog::accept()
{
    BugShareSettings::settings().setValue(SHOW_HIDDEN_SETTING, mShowHidden->isChecked());
    QDialog::accept();
}
