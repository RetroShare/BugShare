/*******************************************************************************
 * BugSharePage.cpp                                                            *
 *                                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify        *
 * it under the terms of the GNU Affero General Public License as published    *
 * by the Free Software Foundation, either version 3 of the License, or        *
 * (at your option) any later version.                                         *
 *******************************************************************************/
#include "BugSharePage.h"
#include "BugShareStore.h"
#include "BugShareIssueDialog.h"
#include "BugShareProjectDialog.h"
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <QSplitter>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QPixmap>
#include <QToolButton>
#include <QSizePolicy>
#include <QTableWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <retroshare/rsinit.h>

BugSharePage::BugSharePage(QWidget* parent) : MainPage(parent), mStore(new BugShareStore), mTable(nullptr)
{
    loadProjects();
    setPageName(tr("BugShare"));
    setHelpText(tr("Decentralized bug tracking for your RetroShare profile."));
    QHBoxLayout* root = new QHBoxLayout(this);
    QFrame* navigation = new QFrame(this);
    navigation->setMinimumWidth(170);
    navigation->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    QVBoxLayout* navigationLayout = new QVBoxLayout(navigation);
    navigationLayout->setContentsMargins(0, 0, 0, 0);
    QHBoxLayout* brandLayout = new QHBoxLayout;
    QLabel* brandIcon = new QLabel(navigation); brandIcon->setPixmap(QPixmap(":/bugshare/gui/images/bugshare-plugin-logo.png").scaled(22, 22, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    QLabel* brand = new QLabel(tr("BugShare"), navigation);
    QFont brandFont = brand->font(); brandFont.setBold(true); brandFont.setPointSize(14); brand->setFont(brandFont);
    brandLayout->addWidget(brandIcon); brandLayout->addWidget(brand); brandLayout->addStretch();
    QToolButton* createProject = new QToolButton(navigation); createProject->setText("+"); createProject->setToolTip(tr("Create project")); brandLayout->addWidget(createProject); navigationLayout->addLayout(brandLayout); navigationLayout->addStretch();
    mProjectHeader = new QLabel(navigation); QFont projectFont = mProjectHeader->font(); projectFont.setBold(true); projectFont.setPointSize(16); mProjectHeader->setFont(projectFont); mProjectHeader->setMinimumHeight(34); mProjectHeader->setVisible(false); navigationLayout->insertWidget(1, mProjectHeader);
    mBackToProjects = new QToolButton(navigation); mBackToProjects->setText(tr("‹ Projects")); mBackToProjects->setToolButtonStyle(Qt::ToolButtonTextOnly); mBackToProjects->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred); mBackToProjects->setVisible(false);
    mEditProject = new QToolButton(navigation); mEditProject->setText(tr("✎")); mEditProject->setToolTip(tr("Edit project")); mEditProject->setMaximumWidth(32); mEditProject->setVisible(false);
    QWidget* projectActions = new QWidget(navigation); QHBoxLayout* projectActionsLayout = new QHBoxLayout(projectActions); projectActionsLayout->setContentsMargins(0, 0, 0, 0); projectActionsLayout->addWidget(mBackToProjects); projectActionsLayout->addWidget(mEditProject); navigationLayout->insertWidget(2, projectActions);
    connect(mBackToProjects, &QToolButton::clicked, this, [this]() { if (mExpandedProject) { mExpandedProject->setText(mExpandedProject->text().replace("▾", "▸")); for (QToolButton* item : mExpandedProjectItems) item->hide(); mExpandedProject = nullptr; mExpandedProjectItems.clear(); } for (QToolButton* child : findChildren<QToolButton*>()) { if (child != mBackToProjects && child != mEditProject && child->text() != "+" && !child->text().contains(tr("Timeline")) && !child->text().contains(tr("Board")) && !child->text().contains(tr("Issues"))) child->show(); } mActiveProjectKey.clear(); mProjectHeader->hide(); mBackToProjects->hide(); mEditProject->hide(); mViewTitle->setText(tr("Select a project")); mFilter->hide(); mTable->hide(); mEmptyView->show(); });
    connect(mEditProject, &QToolButton::clicked, this, [this]() { for (int i = 0; i < mProjects.size(); ++i) { if (QString::fromStdString(mProjects[i].key) == mActiveProjectKey) { BugShareProjectDialog dialog(this); dialog.setProject(mProjects[i]); if (dialog.exec() == QDialog::Accepted) { mProjects[i] = dialog.project(); saveProjects(); mProjectHeader->setText(QString::fromStdString("●  " + mProjects[i].name)); if (mExpandedProject) mExpandedProject->setText(QString::fromStdString("▾  " + mProjects[i].key + "  " + mProjects[i].name)); } break; } } });
    connect(mBackToProjects, &QToolButton::clicked, this, [this]() { for (QPushButton* button : findChildren<QPushButton*>()) { if (button->text() != tr("Create project")) button->hide(); } mViewTitle->hide(); });
    for (const rsbugshare::BugShareProject& project : mProjects)
    {
        QToolButton* projectButton = new QToolButton(navigation); projectButton->setText(QString::fromStdString("▸  " + project.key + "  " + project.name)); projectButton->setToolButtonStyle(Qt::ToolButtonTextOnly); projectButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred); projectButton->setMinimumWidth(170); projectButton->setMinimumHeight(28); navigationLayout->insertWidget(navigationLayout->count() - 1, projectButton);
        QToolButton* timelineButton = new QToolButton(navigation); QToolButton* boardButton = new QToolButton(navigation); QToolButton* issuesButton = new QToolButton(navigation); timelineButton->setText(tr("   Timeline")); boardButton->setText(tr("   Board")); issuesButton->setText(tr("   Issues")); timelineButton->setToolButtonStyle(Qt::ToolButtonTextOnly); boardButton->setToolButtonStyle(Qt::ToolButtonTextOnly); issuesButton->setToolButtonStyle(Qt::ToolButtonTextOnly); timelineButton->setCheckable(true); boardButton->setCheckable(true); issuesButton->setCheckable(true); timelineButton->setAutoExclusive(true); boardButton->setAutoExclusive(true); issuesButton->setAutoExclusive(true); timelineButton->setMinimumWidth(170); boardButton->setMinimumWidth(170); issuesButton->setMinimumWidth(170); timelineButton->setVisible(false); boardButton->setVisible(false); issuesButton->setVisible(false); navigationLayout->insertWidget(navigationLayout->count() - 1, timelineButton); navigationLayout->insertWidget(navigationLayout->count() - 1, boardButton); navigationLayout->insertWidget(navigationLayout->count() - 1, issuesButton);
        connect(projectButton, &QToolButton::clicked, this, [this, project, projectButton, timelineButton, boardButton, issuesButton]() { const bool closing = (mExpandedProject == projectButton); if (mExpandedProject) { mExpandedProject->setText(mExpandedProject->text().replace("▾", "▸")); for (QToolButton* item : mExpandedProjectItems) item->hide(); } mExpandedProject = nullptr; mExpandedProjectItems.clear(); if (closing) return; for (QToolButton* child : findChildren<QToolButton*>()) { if (child != mBackToProjects && child->text() != "+") child->hide(); } mExpandedProject = projectButton; mExpandedProjectItems = { timelineButton, boardButton, issuesButton }; for (QToolButton* item : mExpandedProjectItems) item->show(); boardButton->setChecked(true); projectButton->setText(projectButton->text().replace("▸", "▾")); mActiveProjectKey = QString::fromStdString(project.key); mProjectHeader->setText(QString::fromStdString("●  " + project.name)); mProjectHeader->show(); mBackToProjects->show(); mEditProject->show(); mViewTitle->setText(tr("Board")); mFilter->show(); mTable->show(); for (QPushButton* button : findChildren<QPushButton*>()) button->show(); mTable->setColumnCount(5); mTable->setHorizontalHeaderLabels({tr("To do"), tr("In progress"), tr("In review"), tr("Done"), tr("Bugs")}); mTable->setRowCount(0); });
        connect(issuesButton, &QToolButton::clicked, this, [this]() { mViewTitle->setText(tr("Issues")); refresh(); });
        connect(projectButton, &QToolButton::clicked, this, [this]() { mEditProject->show(); });
        connect(projectButton, &QToolButton::clicked, this, [this]() { mEmptyView->hide(); });
        connect(projectButton, &QToolButton::clicked, this, [this]() { mViewTitle->show(); });
        connect(boardButton, &QToolButton::clicked, this, [this]() { mViewTitle->setText(tr("Board")); mTable->setRowCount(0); mTable->setHorizontalHeaderLabels({tr("To do"), tr("In progress"), tr("In review"), tr("Done"), tr("Bugs")}); });
        connect(timelineButton, &QToolButton::clicked, this, [this]() { mViewTitle->setText(tr("Timeline")); mTable->setRowCount(0); mTable->setHorizontalHeaderLabels({tr("Bug"), tr("Start"), tr("Status"), tr("Priority"), tr("Progress")}); });
    }
    connect(createProject, &QToolButton::clicked, this, [this, navigationLayout]() { BugShareProjectDialog dialog(this); if (dialog.exec() == QDialog::Accepted) { const rsbugshare::BugShareProject project = dialog.project(); mProjects.append(project); mActiveProjectKey = QString::fromStdString(project.key); saveProjects(); QToolButton* projectButton = new QToolButton; projectButton->setText(QString::fromStdString("▸  " + project.key + "  " + project.name)); projectButton->setToolButtonStyle(Qt::ToolButtonTextOnly); projectButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred); navigationLayout->insertWidget(navigationLayout->count() - 1, projectButton); QToolButton* timelineButton = new QToolButton; QToolButton* boardButton = new QToolButton; QToolButton* issuesButton = new QToolButton; timelineButton->setText(tr("   Timeline")); boardButton->setText(tr("   Board")); issuesButton->setText(tr("   Issues")); timelineButton->setToolButtonStyle(Qt::ToolButtonTextOnly); boardButton->setToolButtonStyle(Qt::ToolButtonTextOnly); issuesButton->setToolButtonStyle(Qt::ToolButtonTextOnly); navigationLayout->insertWidget(navigationLayout->count() - 1, timelineButton); navigationLayout->insertWidget(navigationLayout->count() - 1, boardButton); navigationLayout->insertWidget(navigationLayout->count() - 1, issuesButton); connect(projectButton, &QToolButton::clicked, this, [this, navigationLayout, project, projectButton, timelineButton, boardButton, issuesButton]() { const bool open = timelineButton->isVisible(); for (QToolButton* child : navigationLayout->parentWidget()->findChildren<QToolButton*>()) { if (child->text().contains(tr("Timeline")) || child->text().contains(tr("Board")) || child->text().contains(tr("Issues"))) child->setVisible(false); } mActiveProjectKey = QString::fromStdString(project.key); timelineButton->setVisible(!open); boardButton->setVisible(!open); issuesButton->setVisible(!open); projectButton->setText(QString::fromStdString((!open ? "▾  " : "▸  ") + project.key + "  " + project.name)); if (!open) refresh(); }); connect(issuesButton, &QToolButton::clicked, this, [this]() { refresh(); }); connect(boardButton, &QToolButton::clicked, this, [this]() { mTable->setRowCount(0); }); connect(timelineButton, &QToolButton::clicked, this, [this]() { mTable->setRowCount(0); }); } });
    QWidget* content = new QWidget(this); QVBoxLayout* pageLayout = new QVBoxLayout(content);
    QSplitter* splitter = new QSplitter(Qt::Horizontal, this); splitter->setChildrenCollapsible(false); splitter->addWidget(navigation); splitter->addWidget(content); splitter->setStretchFactor(0, 0); splitter->setStretchFactor(1, 1); splitter->setSizes({220, 900});
    QLabel* otherProjectsTitle = new QLabel(tr("OTHER PROJECTS"), navigation);
    QLabel* otherProjectsEmpty = new QLabel(tr("No projects received"), navigation);
    otherProjectsEmpty->setWordWrap(true);
    navigationLayout->insertWidget(navigationLayout->count() - 1, otherProjectsTitle);
    navigationLayout->insertWidget(navigationLayout->count() - 1, otherProjectsEmpty);
    QSettings splitterSettings; splitter->restoreState(splitterSettings.value("bugshare/mainSplitter").toByteArray()); root->addWidget(splitter);
    connect(splitter, &QSplitter::splitterMoved, this, [splitter]() { QSettings settings; settings.setValue("bugshare/mainSplitter", splitter->saveState()); });
    mEmptyView = new QWidget(content); QVBoxLayout* emptyLayout = new QVBoxLayout(mEmptyView); emptyLayout->setAlignment(Qt::AlignCenter);
    QLabel* logo = new QLabel(mEmptyView); logo->setPixmap(QPixmap(":/bugshare/gui/images/bugshare-plugin-logo.png").scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation)); logo->setAlignment(Qt::AlignCenter);
    QLabel* welcome = new QLabel(tr("Welcome to BugShare"), mEmptyView); QFont welcomeFont = welcome->font(); welcomeFont.setBold(true); welcomeFont.setPointSize(20); welcome->setFont(welcomeFont); welcome->setAlignment(Qt::AlignCenter);
    QLabel* description = new QLabel(tr("Decentralized bug tracking for RetroShare.\nCreate a project to organize bugs, board work, and timelines with your peers."), mEmptyView); description->setAlignment(Qt::AlignCenter); description->setWordWrap(true);
    QPushButton* welcomeCreate = new QPushButton(tr("Create project"), mEmptyView); welcomeCreate->setFixedWidth(150); emptyLayout->addWidget(logo); emptyLayout->addWidget(welcome); emptyLayout->addWidget(description); emptyLayout->addWidget(welcomeCreate, 0, Qt::AlignCenter); pageLayout->addWidget(mEmptyView, 1);
    QHBoxLayout* toolbar = new QHBoxLayout;
    mFilter = new QLineEdit;
    mFilter->setPlaceholderText(tr("Search issues"));
    QPushButton* newButton = new QPushButton(tr("New issue"));
    mViewTitle = new QLabel(tr("Issues")); toolbar->addWidget(mViewTitle); toolbar->addStretch(); toolbar->addWidget(mFilter); toolbar->addWidget(newButton); pageLayout->addLayout(toolbar);
    mTable = new QTableWidget(0, 7);
    mTable->setHorizontalHeaderLabels({tr("Type"), tr("Key"), tr("Summary"), tr("Status"), tr("Priority"), tr("Assignee"), tr("Labels")});
    mTable->setSelectionBehavior(QAbstractItemView::SelectRows); mTable->setEditTriggers(QAbstractItemView::NoEditTriggers); mTable->horizontalHeader()->setStretchLastSection(true); pageLayout->addWidget(mTable, 1);
    if (mActiveProjectKey.isEmpty())
    {
        mViewTitle->setText(tr("Select a project"));
        mViewTitle->hide();
        mFilter->hide();
        newButton->hide();
        mTable->hide();
    }
    else
    {
        mEmptyView->hide();
    }
    connect(welcomeCreate, &QPushButton::clicked, createProject, &QPushButton::click);
    connect(newButton, &QPushButton::clicked, this, [this]() { if (mActiveProjectKey.isEmpty()) { QMessageBox::information(this, tr("Create project first"), tr("Create or select a project before creating a bug.")); return; } BugShareIssueDialog dialog(mActiveProjectKey, this); if (dialog.exec() == QDialog::Accepted) { QString error; if (!mStore->add(dialog.issue(), &error)) QMessageBox::warning(this, tr("BugShare"), error); refresh(); } });
        connect(mFilter, &QLineEdit::textChanged, this, &BugSharePage::refresh);
    connect(mTable, &QTableWidget::cellClicked, this, &BugSharePage::selectIssue);
    refresh();
}

void BugSharePage::loadProjects()
{
    QFile file(QString::fromStdString(RsAccounts::AccountDirectory() + "/bugshare_projects.json"));
    if (!file.open(QIODevice::ReadOnly)) return;
    for (const QJsonValue& value : QJsonDocument::fromJson(file.readAll()).array())
    {
        const QJsonObject object = value.toObject(); rsbugshare::BugShareProject project; project.name = object["name"].toString().toStdString(); project.key = object["key"].toString().toStdString(); project.description = object["description"].toString().toStdString(); project.publicProject = object["public"].toBool(); mProjects.append(project);
    }
}

void BugSharePage::saveProjects() const
{
    QJsonArray array;
    for (const rsbugshare::BugShareProject& project : mProjects)
    {
        QJsonObject object; object["name"] = QString::fromStdString(project.name); object["key"] = QString::fromStdString(project.key); object["description"] = QString::fromStdString(project.description); object["public"] = project.publicProject; array.append(object);
    }
    QSaveFile file(QString::fromStdString(RsAccounts::AccountDirectory() + "/bugshare_projects.json"));
    if (file.open(QIODevice::WriteOnly)) { file.write(QJsonDocument(array).toJson(QJsonDocument::Indented)); file.commit(); }
}

void BugSharePage::refresh()
{
    const QString filter = mFilter->text().trimmed(); mTable->setColumnCount(7); mTable->setHorizontalHeaderLabels({tr("Type"), tr("Key"), tr("Summary"), tr("Status"), tr("Priority"), tr("Assignee"), tr("Labels")}); mTable->setRowCount(0);
    for (const BugShareIssue& issue : mStore->all())
    {
        if (!mActiveProjectKey.isEmpty() && issue.projectKey != mActiveProjectKey) continue;
        const QString text = issue.key + " " + issue.summary + " " + issue.status + " " + issue.labels;
        if (!filter.isEmpty() && !text.contains(filter, Qt::CaseInsensitive)) continue;
        const int row = mTable->rowCount(); mTable->insertRow(row);
        mTable->setItem(row, 0, new QTableWidgetItem(issue.type)); mTable->setItem(row, 1, new QTableWidgetItem(issue.key)); mTable->setItem(row, 2, new QTableWidgetItem(issue.summary)); mTable->setItem(row, 3, new QTableWidgetItem(issue.status)); mTable->setItem(row, 4, new QTableWidgetItem(issue.priority)); mTable->setItem(row, 5, new QTableWidgetItem(issue.assignee)); mTable->setItem(row, 6, new QTableWidgetItem(issue.labels));
    }
}

void BugSharePage::newIssue()
{
    mSelectedKey.clear(); mSummary->clear(); mDescription->clear(); mType->setCurrentText(tr("Bug")); mStatus->setCurrentText(tr("Open")); mPriority->setCurrentText(tr("Medium")); mAssignee->clear(); mLabels->clear(); mSummary->setFocus();
}

BugShareIssue BugSharePage::currentIssue() const
{
    BugShareIssue issue; issue.key = mSelectedKey; issue.summary = mSummary->text().trimmed(); issue.description = mDescription->toPlainText(); issue.type = mType->currentText(); issue.status = mStatus->currentText(); issue.priority = mPriority->currentText(); issue.assignee = mAssignee->text().trimmed(); issue.labels = mLabels->text().trimmed(); return issue;
}

void BugSharePage::saveIssue()
{
    QString error; const bool ok = mSelectedKey.isEmpty() ? mStore->add(currentIssue(), &error) : mStore->update(currentIssue(), &error);
    if (!ok) { QMessageBox::warning(this, tr("BugShare"), error); return; } refresh(); newIssue();
}

void BugSharePage::deleteIssue()
{
    if (mSelectedKey.isEmpty()) return;
    if (QMessageBox::question(this, tr("Delete issue"), tr("Delete %1 permanently?").arg(mSelectedKey)) != QMessageBox::Yes) return;
    QString error; if (!mStore->remove(mSelectedKey, &error)) QMessageBox::warning(this, tr("BugShare"), error); refresh(); newIssue();
}

void BugSharePage::selectIssue(int row, int)
{
    const QString key = mTable->item(row, 0)->text();
    for (const BugShareIssue& issue : mStore->all())
    {
        if (issue.key != key) continue;
        mSelectedKey = issue.key;
        return;
    }
}
