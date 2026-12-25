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
#include "BugShareIndicators.h"
#include <QMessageBox>
BugShareIssueDialog::BugShareIssueDialog(const QString& projectKey, const QList<BugShareIssue>& epics, const std::set<RsGxsId>& allowedReporters, QWidget* parent) : QDialog(parent), mUi(new Ui::BugShareIssueDialog), mProjectKey(projectKey)
{
    mUi->setupUi(this);
    setWindowTitle(tr("Create issue — %1").arg(projectKey));
    mUi->title->setText(tr("Create issue in project %1").arg(projectKey));
    for (const QString& value : BugShareIssue::types()) mUi->typeCombo->addItem(QIcon(BugShareIssue::typeIconPath(value)), BugShareIssue::displayName(value), value);
    for (const QString& value : BugShareIssue::priorities()) mUi->priorityCombo->addItem(BugShareIndicators::priorityIcon(value), BugShareIssue::displayName(value), value);
    for (const QString& value : BugShareIssue::severities()) mUi->severityCombo->addItem(BugShareIssue::displayName(value), value);
    mUi->priorityCombo->setCurrentIndex(mUi->priorityCombo->findData("Medium"));
    mUi->severityCombo->setCurrentIndex(mUi->severityCombo->findData("Medium"));
    mUi->epicChooser->setEpics(epics);
    connect(mUi->typeCombo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, [this]() { mUi->epicChooser->setEnabled(!issue().isEpic()); });
    mUi->reporterChooser->loadIds(IDCHOOSER_ID_REQUIRED, RsGxsId());
    connect(mUi->cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(mUi->createButton, &QPushButton::clicked, this, [this, allowedReporters]()
    {
        if (mUi->summaryEdit->text().trimmed().isEmpty())
        {
            QMessageBox::warning(this, tr("Create issue"), tr("Summary is required."));
            return;
        }
        RsGxsId reporter;
        mUi->reporterChooser->getChosenId(reporter);
        if (!allowedReporters.empty() && !allowedReporters.count(reporter))
        {
            QMessageBox::warning(this, tr("Create issue"), tr("The reporter is not a member of the circle of this project, so nobody would receive the issue. Choose another reporter."));
            return;
        }
        accept();
    });
}
BugShareIssue BugShareIssueDialog::issue() const
{
    BugShareIssue result;
    result.projectKey = mProjectKey;
    result.summary = mUi->summaryEdit->text().trimmed();
    result.description = mUi->descriptionEdit->toPlainText();
    result.type = mUi->typeCombo->currentData().toString();
    result.status = BugShareIssue::statuses().first();
    result.priority = mUi->priorityCombo->currentData().toString();
    result.severity = mUi->severityCombo->currentData().toString();
    if (!result.isEpic()) result.epicKey = mUi->epicChooser->epicKey();
    result.startDate = mUi->startChooser->date();
    result.dueDate = mUi->dueChooser->date();
    result.labels = mUi->labelsChooser->labels();
    result.assigneeId = mUi->assigneeChooser->assigneeId();
    result.assignee = mUi->assigneeChooser->assigneeName();
    RsGxsId reporter;
    mUi->reporterChooser->getChosenId(reporter);
    if (!reporter.isNull())
    {
        result.reporterId = QString::fromStdString(reporter.toStdString());
        result.reporter = result.reporterName();
    }
    return result;
}
