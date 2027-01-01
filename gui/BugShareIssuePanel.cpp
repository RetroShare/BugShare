/*******************************************************************************
 * BugShareIssuePanel.cpp                                                      *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareIssuePanel.h"
#include "ui_BugShareIssuePanel.h"
#include "BugShareAvatars.h"
#include "BugShareIndicators.h"
#include <QDateTime>
#include <QLocale>

namespace
{
    QString displayDate(const QString& value)
    {
        const QDateTime date = QDateTime::fromString(value, Qt::ISODate);
        return date.isValid() ? QLocale().toString(date.toLocalTime(), QLocale::ShortFormat) : value;
    }
}

BugShareIssuePanel::BugShareIssuePanel(QWidget* parent) : QWidget(parent), mUi(new Ui::BugShareIssuePanel)
{
    mUi->setupUi(this);
    for (const QString& value : BugShareIssue::types()) mUi->typeCombo->addItem(QIcon(BugShareIssue::typeIconPath(value)), BugShareIssue::displayName(value), value);
    for (const QString& value : BugShareIssue::statuses()) mUi->statusCombo->addItem(BugShareIssue::displayName(value), value);
    for (const QString& value : BugShareIssue::priorities()) mUi->priorityCombo->addItem(BugShareIndicators::priorityIcon(value), BugShareIssue::displayName(value), value);
    for (const QString& value : BugShareIssue::severities()) mUi->severityCombo->addItem(BugShareIssue::displayName(value), value);

    connect(mUi->summaryEdit, &QLineEdit::textChanged, this, &BugShareIssuePanel::updateButtons);
    connect(mUi->labelsChooser, &BugShareLabelChooser::labelsChanged, this, &BugShareIssuePanel::updateButtons);
    connect(mUi->descriptionEdit, &QPlainTextEdit::textChanged, this, &BugShareIssuePanel::updateButtons);
    for (QComboBox* combo : QList<QComboBox*>{mUi->typeCombo, mUi->statusCombo, mUi->priorityCombo, mUi->severityCombo, mUi->assigneeChooser, mUi->epicChooser})
    {
        connect(combo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &BugShareIssuePanel::updateButtons);
    }
    connect(mUi->startChooser, &BugShareDateChooser::dateChanged, this, &BugShareIssuePanel::updateButtons);
    connect(mUi->dueChooser, &BugShareDateChooser::dateChanged, this, &BugShareIssuePanel::updateButtons);
    connect(BugShareAvatars::instance(), &BugShareAvatars::loaded, this, [this](const QString& id) { if (id == mIssue.reporterId) updateReporter(); });
    connect(mUi->saveButton, &QPushButton::clicked, this, &BugShareIssuePanel::saveRequested);
    connect(mUi->deleteButton, &QPushButton::clicked, this, [this]() { if (mIssue.hidden) emit unhideRequested(); else emit deleteRequested(); });
    connect(mUi->closeButton, &QToolButton::clicked, this, &BugShareIssuePanel::closeRequested);
    updateButtons();
}

BugShareIssuePanel::~BugShareIssuePanel()
{
    delete mUi;
}

void BugShareIssuePanel::setEpics(const QList<BugShareIssue>& epics)
{
    mUi->epicChooser->setEpics(epics);
}

void BugShareIssuePanel::setCircleMembers(const std::set<RsGxsId>& members)
{
    mUi->assigneeChooser->setCircleMembers(members);
}

void BugShareIssuePanel::setIssue(const BugShareIssue& issue)
{
    mIssue = issue;
    mUi->keyLabel->setText(issue.key);
    mUi->summaryEdit->setText(issue.summary);
    mUi->summaryEdit->setCursorPosition(0);
    selectValue(mUi->typeCombo, issue.type);
    selectValue(mUi->statusCombo, issue.status);
    selectValue(mUi->priorityCombo, issue.priority);
    selectValue(mUi->severityCombo, issue.severity);
    mUi->assigneeChooser->setAssignee(issue.assigneeId, issue.assigneeName());
    mUi->assigneeChooser->reload();
    mUi->labelsChooser->setLabels(issue.labels);
    mUi->epicChooser->setEpicKey(issue.epicKey);
    mUi->startChooser->setDate(issue.startDate);
    mUi->dueChooser->setDate(issue.dueDate);
    updateReporter();
    mUi->createdValue->setText(displayDate(issue.created));
    mUi->updatedValue->setText(displayDate(issue.updated));
    mUi->descriptionEdit->setPlainText(issue.description);
    mShown = this->issue().toJson();
    updateButtons();
}

BugShareIssue BugShareIssuePanel::originalIssue() const
{
    // From the form, because it can write a value in another way, such as the labels
    return BugShareIssue::fromJson(mShown);
}

void BugShareIssuePanel::hideCloseButton()
{
    mUi->closeButton->hide();
}

void BugShareIssuePanel::setPermissions(bool canEdit, bool canDelete)
{
    canEdit = canEdit && !mIssue.hidden;
    mCanEdit = canEdit;
    mUi->summaryEdit->setReadOnly(!canEdit);
    mUi->descriptionEdit->setReadOnly(!canEdit);
    for (QWidget* field : QList<QWidget*>{mUi->typeCombo, mUi->statusCombo, mUi->priorityCombo, mUi->severityCombo, mUi->assigneeChooser, mUi->labelsChooser, mUi->startChooser, mUi->dueChooser})
    {
        field->setEnabled(canEdit);
    }
    mUi->permissionLabel->setVisible(!canEdit);
    mUi->permissionLabel->setText(!mIssue.hidden ? tr("Only the project owner, the reporter and the assignee can change this issue.")
        : canDelete ? tr("This issue is hidden for everyone. Unhide it to change it.") : tr("This issue is hidden for everyone. Only the project owner and the reporter can unhide it."));
    mUi->sizeLabel->setVisible(canEdit);
    mUi->saveButton->setVisible(canEdit);
    mUi->deleteButton->setVisible(canDelete);
    mUi->deleteButton->setText(mIssue.hidden ? tr("Unhide for everyone") : mIssue.id.isEmpty() ? tr("Delete") : tr("Hide for everyone"));
    updateButtons();
}

BugShareIssue BugShareIssuePanel::issue() const
{
    BugShareIssue result = mIssue;
    result.summary = mUi->summaryEdit->text().trimmed();
    result.type = mUi->typeCombo->currentData().toString();
    result.status = mUi->statusCombo->currentData().toString();
    result.priority = mUi->priorityCombo->currentData().toString();
    result.severity = mUi->severityCombo->currentData().toString();
    result.assigneeId = mUi->assigneeChooser->assigneeId();
    // The stored nickname only changes when somebody else is chosen
    if (result.assigneeId.isEmpty() || result.assigneeId != mIssue.assigneeId) result.assignee = mUi->assigneeChooser->assigneeName();
    result.labels = mUi->labelsChooser->labels();
    result.epicKey = result.isEpic() ? QString() : mUi->epicChooser->epicKey();
    result.startDate = mUi->startChooser->date();
    result.dueDate = mUi->dueChooser->date();
    result.description = mUi->descriptionEdit->toPlainText();
    return result;
}

bool BugShareIssuePanel::isModified() const
{
    return issue().toJson() != mShown;
}

void BugShareIssuePanel::updateReporter()
{
    const QString reporter = mIssue.reporterName();
    mUi->reporterValue->setText(reporter.isEmpty() ? tr("Not recorded") : reporter);
    mUi->reporterAvatar->setVisible(!reporter.isEmpty());
    mUi->reporterAvatar->setPixmap(BugShareAvatars::instance()->icon(mIssue.reporterId).pixmap(20, 20));
}

void BugShareIssuePanel::updateButtons()
{
    const BugShareIssue edited = issue();
    const bool fits = BugShareIndicators::showSize(mUi->sizeLabel, originalIssue(), edited);
    mUi->saveButton->setEnabled(fits && edited.toJson() != mShown);
    mUi->epicChooser->setEnabled(mCanEdit && !edited.isEpic());
}

void BugShareIssuePanel::selectValue(QComboBox* combo, const QString& value)
{
    int index = combo->findData(value);
    if (index < 0)
    {
        // Keep a value this version does not know instead of replacing it
        combo->addItem(BugShareIssue::displayName(value), value);
        index = combo->count() - 1;
    }
    combo->setCurrentIndex(index);
}
