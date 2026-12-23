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
#include "BugShareAvatars.h"
#include "BugShareBoard.h"
#include "BugShareIssueDialog.h"
#include "BugShareIssuePanel.h"
#include "BugShareLabels.h"
#include "BugShareProjectDialog.h"
#include "BugShareTimeline.h"
#include <QButtonGroup>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <retroshare/rsinit.h>

namespace
{
    // Columns of the Issues view
    const int COLUMN_ASSIGNEE = 5;
    const int COLUMN_LABELS = 6;
    const int ROLE_ASSIGNEE_ID = Qt::UserRole + 1;

    QString projectText(const rsbugshare::BugShareProject& project)
    {
        return QString::fromStdString(project.key + "  " + project.name);
    }

    QToolButton* createNavigationButton(const QString& text, QWidget* parent)
    {
        QToolButton* button = new QToolButton(parent);
        button->setText(text);
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        button->setMinimumHeight(28);
        return button;
    }

    // Restores the splitter from the settings and saves it whenever the user moves it
    void rememberSplitter(QSplitter* splitter, const QString& name)
    {
        splitter->restoreState(QSettings().value(name).toByteArray());
        QObject::connect(splitter, &QSplitter::splitterMoved, splitter, [splitter, name]() { QSettings().setValue(name, splitter->saveState()); });
    }
}

BugSharePage::BugSharePage(QWidget* parent) : MainPage(parent)
{
    setPageName(tr("BugShare"));
    setHelpText(tr("Decentralized bug tracking for your RetroShare profile."));

    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(createNavigation());
    splitter->addWidget(createContent());
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({220, 900});
    rememberSplitter(splitter, "bugshare/mainSplitter");
    QHBoxLayout* root = new QHBoxLayout(this);
    root->addWidget(splitter);

    loadProjects();
    for (const rsbugshare::BugShareProject& project : mProjects) addProjectButton(project);
    closeProject();
}

QWidget* BugSharePage::createNavigation()
{
    QFrame* navigation = new QFrame(this);
    navigation->setMinimumWidth(170);
    QVBoxLayout* layout = new QVBoxLayout(navigation);
    layout->setContentsMargins(0, 0, 0, 0);

    QLabel* brandIcon = new QLabel(navigation);
    brandIcon->setPixmap(QPixmap(":/bugshare/gui/images/bugshare-plugin-logo.png").scaled(22, 22, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    QLabel* brand = new QLabel(tr("BugShare"), navigation);
    QFont brandFont = brand->font();
    brandFont.setBold(true);
    brandFont.setPointSize(14);
    brand->setFont(brandFont);
    QToolButton* createButton = new QToolButton(navigation);
    createButton->setIcon(QIcon(":/bugshare/gui/images/project-create.png"));
    createButton->setIconSize(QSize(18, 18));
    createButton->setToolTip(tr("Create project"));
    connect(createButton, &QToolButton::clicked, this, &BugSharePage::createProject);
    QHBoxLayout* brandLayout = new QHBoxLayout;
    brandLayout->addWidget(brandIcon);
    brandLayout->addWidget(brand);
    brandLayout->addStretch();
    brandLayout->addWidget(createButton);
    layout->addLayout(brandLayout);

    mProjectHeader = new QLabel(navigation);
    mProjectHeader->setTextFormat(Qt::PlainText);
    QFont projectFont = mProjectHeader->font();
    projectFont.setBold(true);
    projectFont.setPointSize(16);
    mProjectHeader->setFont(projectFont);
    mProjectHeader->setMinimumHeight(34);
    layout->addWidget(mProjectHeader);

    // Shown while a project is open
    mProjectActions = new QWidget(navigation);
    QVBoxLayout* actionsLayout = new QVBoxLayout(mProjectActions);
    actionsLayout->setContentsMargins(0, 0, 0, 0);
    QToolButton* backButton = createNavigationButton(tr("‹ Projects"), mProjectActions);
    connect(backButton, &QToolButton::clicked, this, &BugSharePage::closeProject);
    QToolButton* editButton = new QToolButton(mProjectActions);
    editButton->setIcon(QIcon(":/bugshare/gui/images/project-edit.png"));
    editButton->setIconSize(QSize(18, 18));
    editButton->setToolTip(tr("Edit project"));
    editButton->setMaximumWidth(32);
    connect(editButton, &QToolButton::clicked, this, &BugSharePage::editProject);
    QHBoxLayout* backLayout = new QHBoxLayout;
    backLayout->addWidget(backButton);
    backLayout->addWidget(editButton);
    actionsLayout->addLayout(backLayout);

    mViewButtons = new QButtonGroup(this);
    const QList<QPair<View, QString>> views = {{ViewTimeline, tr("Timeline")}, {ViewBoard, tr("Board")}, {ViewIssues, tr("Issues")}};
    for (const QPair<View, QString>& view : views)
    {
        QToolButton* button = createNavigationButton(view.second, mProjectActions);
        button->setCheckable(true);
        mViewButtons->addButton(button, view.first);
        actionsLayout->addWidget(button);
        const View target = view.first;
        connect(button, &QToolButton::clicked, this, [this, target]()
        {
            if (target != mView && !leaveIssue())
            {
                mViewButtons->button(mView)->setChecked(true);
                return;
            }
            showView(target);
        });
    }
    layout->addWidget(mProjectActions);

    mProjectListLayout = new QVBoxLayout;
    layout->addLayout(mProjectListLayout);
    layout->addStretch();

    layout->addWidget(new QLabel(tr("OTHER PROJECTS"), navigation));
    QLabel* otherProjectsEmpty = new QLabel(tr("No projects received"), navigation);
    otherProjectsEmpty->setWordWrap(true);
    layout->addWidget(otherProjectsEmpty);
    return navigation;
}

QWidget* BugSharePage::createContent()
{
    QWidget* content = new QWidget(this);
    QVBoxLayout* pageLayout = new QVBoxLayout(content);

    mEmptyView = new QWidget(content);
    QVBoxLayout* emptyLayout = new QVBoxLayout(mEmptyView);
    emptyLayout->setAlignment(Qt::AlignCenter);
    QLabel* logo = new QLabel(mEmptyView);
    logo->setPixmap(QPixmap(":/bugshare/gui/images/bugshare-plugin-logo.png").scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);
    QLabel* welcome = new QLabel(tr("Welcome to BugShare"), mEmptyView);
    QFont welcomeFont = welcome->font();
    welcomeFont.setBold(true);
    welcomeFont.setPointSize(20);
    welcome->setFont(welcomeFont);
    welcome->setAlignment(Qt::AlignCenter);
    QLabel* description = new QLabel(tr("Decentralized bug tracking for RetroShare.\nCreate a project to organize bugs, board work, and timelines with your peers."), mEmptyView);
    description->setAlignment(Qt::AlignCenter);
    description->setWordWrap(true);
    QPushButton* welcomeCreate = new QPushButton(tr("Create project"), mEmptyView);
    welcomeCreate->setFixedWidth(150);
    connect(welcomeCreate, &QPushButton::clicked, this, &BugSharePage::createProject);
    emptyLayout->addWidget(logo);
    emptyLayout->addWidget(welcome);
    emptyLayout->addWidget(description);
    emptyLayout->addWidget(welcomeCreate, 0, Qt::AlignCenter);
    pageLayout->addWidget(mEmptyView, 1);

    mProjectView = new QWidget(content);
    QVBoxLayout* projectLayout = new QVBoxLayout(mProjectView);
    projectLayout->setContentsMargins(0, 0, 0, 0);
    mViewTitle = new QLabel(mProjectView);
    QFont titleFont = mViewTitle->font();
    titleFont.setBold(true);
    titleFont.setPointSize(18);
    mViewTitle->setFont(titleFont);
    mFilter = new QLineEdit(mProjectView);
    mFilter->setPlaceholderText(tr("Search issues"));
    connect(mFilter, &QLineEdit::textChanged, this, &BugSharePage::refresh);
    mNewIssue = new QPushButton(tr("New issue"), mProjectView);
    connect(mNewIssue, &QPushButton::clicked, this, &BugSharePage::newIssue);
    QHBoxLayout* toolbar = new QHBoxLayout;
    toolbar->addWidget(mViewTitle);
    toolbar->addStretch();
    toolbar->addWidget(mFilter);
    toolbar->addWidget(mNewIssue);
    projectLayout->addLayout(toolbar);

    mTable = new QTableWidget(mProjectView);
    mTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    mTable->setSelectionMode(QAbstractItemView::SingleSelection);
    mTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mTable->horizontalHeader()->setStretchLastSection(true);
    mTable->setIconSize(QSize(20, 20));
    mTable->setItemDelegateForColumn(COLUMN_LABELS, new BugShareLabelDelegate(mTable));
    connect(BugShareLabels::instance(), &BugShareLabels::colorsChanged, mTable->viewport(), static_cast<void (QWidget::*)()>(&QWidget::update));
    connect(BugShareAvatars::instance(), &BugShareAvatars::loaded, this, &BugSharePage::updateAssignee);
    // Queued, because leaving a modified bug opens a message box
    connect(mTable, &QTableWidget::itemSelectionChanged, this, &BugSharePage::selectionChanged, Qt::QueuedConnection);

    mBoard = new BugShareBoard(mProjectView);
    connect(mBoard, &BugShareBoard::issueClicked, this, &BugSharePage::switchIssue, Qt::QueuedConnection);
    connect(mBoard, &BugShareBoard::moveRequested, this, &BugSharePage::moveIssue, Qt::QueuedConnection);
    mTimeline = new BugShareTimeline(mProjectView);
    connect(mTimeline, &BugShareTimeline::issueClicked, this, &BugSharePage::switchIssue, Qt::QueuedConnection);
    connect(mTimeline, &BugShareTimeline::datesChanged, this, &BugSharePage::scheduleIssue, Qt::QueuedConnection);
    mViews = new QStackedWidget(mProjectView);
    mViews->addWidget(mTable);
    mViews->addWidget(mBoard);
    mViews->addWidget(mTimeline);

    // Scrolls in a low window instead of making the window higher
    mPanelArea = new QScrollArea(mProjectView);
    mPanelArea->setFrameShape(QFrame::NoFrame);
    mPanelArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mPanelArea->setWidgetResizable(true);
    mPanel = new BugShareIssuePanel(mPanelArea);
    mPanelArea->setWidget(mPanel);
    mPanelArea->setMinimumWidth(mPanel->minimumSizeHint().width() + mPanelArea->verticalScrollBar()->sizeHint().width());
    mPanelArea->hide();
    connect(mPanel, &BugShareIssuePanel::saveRequested, this, &BugSharePage::saveIssue);
    connect(mPanel, &BugShareIssuePanel::deleteRequested, this, &BugSharePage::deleteIssue);
    connect(mPanel, &BugShareIssuePanel::closeRequested, this, [this]() { if (leaveIssue()) closeIssue(); });

    QSplitter* issueSplitter = new QSplitter(Qt::Horizontal, mProjectView);
    issueSplitter->setChildrenCollapsible(false);
    issueSplitter->addWidget(mViews);
    issueSplitter->addWidget(mPanelArea);
    issueSplitter->setStretchFactor(0, 1);
    issueSplitter->setStretchFactor(1, 0);
    issueSplitter->setSizes({560, 340});
    rememberSplitter(issueSplitter, "bugshare/issueSplitter");
    projectLayout->addWidget(issueSplitter, 1);
    pageLayout->addWidget(mProjectView, 1);
    return content;
}

void BugSharePage::addProjectButton(const rsbugshare::BugShareProject& project)
{
    QToolButton* button = createNavigationButton(projectText(project), mProjectHeader->parentWidget());
    connect(button, &QToolButton::clicked, this, [this, button]() { openProject(mProjectButtons.indexOf(button)); });
    mProjectButtons.append(button);
    mProjectListLayout->addWidget(button);
}

void BugSharePage::createProject()
{
    if (!leaveIssue()) return;
    BugShareProjectDialog dialog(this);
    while (dialog.exec() == QDialog::Accepted)
    {
        const rsbugshare::BugShareProject project = dialog.project();
        bool keyUsed = false;
        for (const rsbugshare::BugShareProject& other : mProjects) keyUsed = keyUsed || other.key == project.key;
        if (keyUsed)
        {
            QMessageBox::warning(this, tr("Create project"), tr("Another project already uses the key %1.").arg(QString::fromStdString(project.key)));
            continue;
        }
        mProjects.append(project);
        QString error;
        if (!saveProjects(&error))
        {
            mProjects.removeLast();
            QMessageBox::warning(this, tr("Create project"), error);
            continue;
        }
        addProjectButton(project);
        openProject(mProjects.size() - 1);
        return;
    }
}

void BugSharePage::editProject()
{
    if (mActiveProject < 0) return;
    const rsbugshare::BugShareProject previous = mProjects[mActiveProject];
    BugShareProjectDialog dialog(this);
    dialog.setProject(previous);
    if (dialog.exec() != QDialog::Accepted) return;
    rsbugshare::BugShareProject project = dialog.project();
    project.groupId = previous.groupId;
    mProjects[mActiveProject] = project;
    QString error;
    if (!saveProjects(&error))
    {
        mProjects[mActiveProject] = previous;
        QMessageBox::warning(this, tr("Edit project"), error);
        return;
    }
    mProjectHeader->setText(QString::fromStdString("●  " + project.name));
    mProjectButtons[mActiveProject]->setText(projectText(project));
}

void BugSharePage::openProject(int index)
{
    if (index < 0 || index >= mProjects.size()) return;
    closeIssue();
    mActiveProject = index;
    for (QToolButton* button : mProjectButtons) button->hide();
    mProjectHeader->setText(QString::fromStdString("●  " + mProjects[index].name));
    mProjectHeader->show();
    mProjectActions->show();
    mEmptyView->hide();
    mProjectView->show();
    {
        const QSignalBlocker blocker(mFilter);
        mFilter->clear();
    }
    mTimeline->showToday();
    showView(ViewIssues);
}

void BugSharePage::closeProject()
{
    if (!leaveIssue()) return;
    closeIssue();
    mActiveProject = -1;
    mProjectHeader->hide();
    mProjectActions->hide();
    for (QToolButton* button : mProjectButtons) button->show();
    mProjectView->hide();
    mEmptyView->show();
}

void BugSharePage::showView(View view)
{
    mView = view;
    mViewButtons->button(view)->setChecked(true);
    switch (view)
    {
    case ViewTimeline:
        mViewTitle->setText(tr("Timeline"));
        mViews->setCurrentWidget(mTimeline);
        break;
    case ViewBoard:
        mViewTitle->setText(tr("Board"));
        mViews->setCurrentWidget(mBoard);
        break;
    case ViewIssues:
        mViewTitle->setText(tr("Issues"));
        mViews->setCurrentWidget(mTable);
        break;
    }
    refresh();
    if (view == ViewIssues) mTable->setColumnWidth(2, 260); // Summary
}

void BugSharePage::refresh()
{
    const QString filter = mFilter->text().trimmed();
    const QString projectKey = activeProjectKey();
    QStringList projectLabels;
    QList<BugShareIssue> projectIssues;
    QList<BugShareIssue> issues;
    QStringList found;
    for (const BugShareIssue& issue : mStore.all())
    {
        if (issue.projectKey != projectKey) continue;
        projectIssues.append(issue);
        for (const QString& label : BugShareLabels::split(issue.labels))
        {
            if (!projectLabels.contains(label, Qt::CaseInsensitive)) projectLabels.append(label);
        }
        const QString text = issue.key + " " + issue.summary + " " + BugShareIssue::displayName(issue.status) + " " + issue.labels;
        if (!filter.isEmpty() && !text.contains(filter, Qt::CaseInsensitive)) continue;
        issues.append(issue);
        found.append(issue.key);
    }
    BugShareLabels::instance()->setKnownLabels(projectLabels);
    switch (mView)
    {
    case ViewTimeline: mTimeline->setIssues(projectIssues, found); break;
    case ViewBoard: mBoard->setIssues(issues); break;
    case ViewIssues: fillTable(issues); break;
    }
    selectRow(mSelectedKey);
}

void BugSharePage::fillTable(const QList<BugShareIssue>& issues)
{
    const QSignalBlocker blocker(mTable);
    const QStringList headers = {tr("Type"), tr("Key"), tr("Summary"), tr("Status"), tr("Priority"), tr("Assignee"), tr("Labels")};
    mTable->setRowCount(0);
    mTable->setColumnCount(headers.size());
    mTable->setHorizontalHeaderLabels(headers);

    for (const BugShareIssue& issue : issues)
    {
        const int row = mTable->rowCount();
        mTable->insertRow(row);
        const QStringList values = {BugShareIssue::displayName(issue.type), issue.key, issue.summary, BugShareIssue::displayName(issue.status), BugShareIssue::displayName(issue.priority), issue.assigneeName(), issue.labels};
        for (int column = 0; column < values.size(); ++column)
        {
            QTableWidgetItem* item = new QTableWidgetItem(values[column]);
            item->setData(Qt::UserRole, issue.key);
            mTable->setItem(row, column, item);
        }
        mTable->item(row, 0)->setIcon(QIcon(BugShareIssue::typeIconPath(issue.type)));
        if (!values[COLUMN_ASSIGNEE].isEmpty())
        {
            QTableWidgetItem* assignee = mTable->item(row, COLUMN_ASSIGNEE);
            assignee->setData(ROLE_ASSIGNEE_ID, issue.assigneeId);
            assignee->setIcon(BugShareAvatars::instance()->icon(issue.assigneeId));
        }
    }
}

// Shows the avatar and nickname of an identity that was not loaded yet when the list was filled
void BugSharePage::updateAssignee(const QString& id)
{
    mBoard->updateAssignee(id);
    if (mView != ViewIssues) return;
    for (int row = 0; row < mTable->rowCount(); ++row)
    {
        QTableWidgetItem* item = mTable->item(row, COLUMN_ASSIGNEE);
        if (item->data(ROLE_ASSIGNEE_ID).toString() != id) continue;
        BugShareIssue issue;
        if (mStore.find(item->data(Qt::UserRole).toString(), issue)) item->setText(issue.assigneeName());
        item->setIcon(BugShareAvatars::instance()->icon(id));
    }
}

void BugSharePage::newIssue()
{
    if (mActiveProject < 0 || !leaveIssue()) return;
    BugShareIssueDialog dialog(activeProjectKey(), activeEpics(), this);
    while (dialog.exec() == QDialog::Accepted)
    {
        QString error;
        if (mStore.add(dialog.issue(), &error))
        {
            refresh();
            // The open issue can now be added to a new epic
            if (!mSelectedKey.isEmpty()) openIssue(mSelectedKey);
            return;
        }
        QMessageBox::warning(this, tr("BugShare"), error);
    }
}

bool BugSharePage::saveIssue()
{
    if (mSelectedKey.isEmpty()) return false;
    QString error;
    if (!mStore.update(mPanel->issue(), &error))
    {
        QMessageBox::warning(this, tr("BugShare"), error);
        return false;
    }
    refresh();
    openIssue(mSelectedKey);
    return true;
}

void BugSharePage::deleteIssue()
{
    if (mSelectedKey.isEmpty()) return;
    if (QMessageBox::question(this, tr("Delete issue"), tr("Delete %1 permanently?").arg(mSelectedKey)) != QMessageBox::Yes) return;
    QString error;
    if (!mStore.remove(mSelectedKey, &error))
    {
        QMessageBox::warning(this, tr("BugShare"), error);
        return;
    }
    closeIssue();
    refresh();
}

void BugSharePage::selectionChanged()
{
    const QList<QTableWidgetItem*> items = mTable->selectedItems();
    const QString key = items.isEmpty() ? QString() : items.first()->data(Qt::UserRole).toString();
    switchIssue(key);
}

// Opens another issue, or none if the key is empty
void BugSharePage::switchIssue(const QString& key)
{
    if (key == mSelectedKey) return;
    if (!leaveIssue())
    {
        selectRow(mSelectedKey);
        return;
    }
    if (key.isEmpty()) closeIssue(); else openIssue(key);
}

// Changes the status of an issue that was dragged on the board
void BugSharePage::moveIssue(const QString& key, const QString& status)
{
    BugShareIssue issue;
    if (!leaveIssue() || !mStore.find(key, issue)) return;
    issue.status = status;
    changeIssue(issue);
}

// Changes the dates of an issue that was dragged on the timeline
void BugSharePage::scheduleIssue(const QString& key, const QDate& startDate, const QDate& dueDate)
{
    BugShareIssue issue;
    if (!leaveIssue() || !mStore.find(key, issue)) return;
    issue.startDate = startDate;
    issue.dueDate = dueDate;
    changeIssue(issue);
}

void BugSharePage::changeIssue(const BugShareIssue& issue)
{
    QString error;
    if (!mStore.update(issue, &error))
    {
        QMessageBox::warning(this, tr("BugShare"), error);
        return;
    }
    refresh();
    if (!mSelectedKey.isEmpty()) openIssue(mSelectedKey);
}

void BugSharePage::openIssue(const QString& key)
{
    BugShareIssue issue;
    if (!mStore.find(key, issue))
    {
        closeIssue();
        return;
    }
    mSelectedKey = key;
    mPanel->setEpics(activeEpics());
    mPanel->setIssue(issue);
    mPanelArea->show();
    selectRow(key);
}

void BugSharePage::closeIssue()
{
    mSelectedKey.clear();
    mPanelArea->hide();
    selectRow(QString());
}

// Offers to save unsaved edits. Returns false if the user wants to keep editing.
bool BugSharePage::leaveIssue()
{
    if (mSelectedKey.isEmpty() || !mPanel->isModified()) return true;
    const QMessageBox::StandardButton answer = QMessageBox::question(this, tr("Unsaved changes"), tr("Save your changes to %1?").arg(mSelectedKey),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Save) return saveIssue();
    if (answer != QMessageBox::Discard) return false;
    openIssue(mSelectedKey);
    return true;
}

void BugSharePage::selectRow(const QString& key)
{
    mBoard->selectIssue(key);
    mTimeline->selectIssue(key);
    const QSignalBlocker blocker(mTable);
    mTable->clearSelection();
    if (key.isEmpty()) return;
    for (int row = 0; row < mTable->rowCount(); ++row)
    {
        if (mTable->item(row, 0)->data(Qt::UserRole).toString() != key) continue;
        mTable->selectRow(row);
        return;
    }
}

QString BugSharePage::activeProjectKey() const
{
    return mActiveProject < 0 ? QString() : QString::fromStdString(mProjects[mActiveProject].key);
}

QList<BugShareIssue> BugSharePage::activeEpics() const
{
    QList<BugShareIssue> epics;
    for (const BugShareIssue& issue : mStore.all())
    {
        if (issue.isEpic() && issue.projectKey == activeProjectKey()) epics.append(issue);
    }
    return epics;
}

void BugSharePage::loadProjects()
{
    QFile file(QString::fromStdString(RsAccounts::AccountDirectory() + "/bugshare_projects.json"));
    if (!file.open(QIODevice::ReadOnly)) return;
    for (const QJsonValue& value : QJsonDocument::fromJson(file.readAll()).array())
    {
        const QJsonObject object = value.toObject();
        rsbugshare::BugShareProject project;
        project.name = object["name"].toString().toStdString();
        project.key = object["key"].toString().toStdString();
        project.description = object["description"].toString().toStdString();
        project.publicProject = object["public"].toBool();
        const std::string owner = object["owner"].toString().toStdString();
        if (!owner.empty()) project.ownerId = RsGxsId(owner);
        mProjects.append(project);
    }
}

bool BugSharePage::saveProjects(QString* error) const
{
    QJsonArray array;
    for (const rsbugshare::BugShareProject& project : mProjects)
    {
        QJsonObject object;
        object["name"] = QString::fromStdString(project.name);
        object["key"] = QString::fromStdString(project.key);
        object["description"] = QString::fromStdString(project.description);
        object["public"] = project.publicProject;
        if (!project.ownerId.isNull()) object["owner"] = QString::fromStdString(project.ownerId.toStdString());
        array.append(object);
    }
    QSaveFile file(QString::fromStdString(RsAccounts::AccountDirectory() + "/bugshare_projects.json"));
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(array).toJson(QJsonDocument::Indented)) < 0 || !file.commit())
    {
        if (error) *error = tr("Could not save BugShare data to the RetroShare profile.");
        return false;
    }
    return true;
}
