/*******************************************************************************
 * BugShareIssueDialog.cpp                                                     *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareIssueDialog.h"
#include "ui_BugShareIssueDialog.h"
#include <QMessageBox>
BugShareIssueDialog::BugShareIssueDialog(const QString& projectKey, QWidget* parent) : QDialog(parent), mUi(new Ui::BugShareIssueDialog), mProjectKey(projectKey)
{
    mUi->setupUi(this);
    setWindowTitle(tr("Create bug — %1").arg(projectKey));
    mUi->title->setText(tr("Create bug in project %1").arg(projectKey));
    mUi->priorityCombo->addItems({tr("Highest"), tr("High"), tr("Medium"), tr("Low"), tr("Lowest")});
    mUi->severityCombo->addItems({tr("Critical"), tr("High"), tr("Medium"), tr("Low")});
    connect(mUi->cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(mUi->createButton, &QPushButton::clicked, this, [this]() { if (mUi->summaryEdit->text().trimmed().isEmpty()) { QMessageBox::warning(this, tr("Create bug"), tr("Summary is required.")); return; } accept(); });
}
BugShareIssue BugShareIssueDialog::issue() const
{
    BugShareIssue result; result.projectKey = mProjectKey; result.summary = mUi->summaryEdit->text().trimmed(); result.description = mUi->descriptionEdit->toPlainText(); result.type = "Bug"; result.status = "Open"; result.priority = mUi->priorityCombo->currentText(); result.labels = mUi->labelsEdit->text().trimmed(); result.assignee = mUi->assigneeEdit->text().trimmed(); return result;
}
