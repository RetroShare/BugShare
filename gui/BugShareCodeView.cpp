/*******************************************************************************
 * BugShareCodeView.cpp                                                        *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareCodeView.h"
#include "BugShareCommitGraph.h"
#include "BugShareSettings.h"
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
    enum Column { ColumnGraph, ColumnTitle, ColumnIssues, ColumnAuthor, ColumnDate, ColumnHash, ColumnCount };
    const int ROLE_HASH = Qt::UserRole;
    const int ROLE_ISSUES = Qt::UserRole + 1;
    const int NARROW_WIDTH = 650;
    const int EMPTY_TEXT_WIDTH = 460;
    const int LOGO_SIZE = 96;
    const char* const RETROGIT_ADDRESS = "https://github.com/defnax/retroGit";

    // The code symbol in the style of the BugShare logo
    QPixmap codeLogo(qreal pixelRatio)
    {
        const QRect symbol(20, 20, 56, 56);
        QPixmap white = QPixmap(":/bugshare/gui/images/nav-code.png").scaled(symbol.size() * pixelRatio, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        {
            QPainter tint(&white);
            tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
            tint.fillRect(white.rect(), Qt::white);
        }
        QPixmap logo(QSize(LOGO_SIZE, LOGO_SIZE) * pixelRatio);
        logo.setDevicePixelRatio(pixelRatio);
        logo.fill(Qt::transparent);
        QPainter painter(&logo);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0x00, 0x36, 0xa7));
        painter.drawRoundedRect(0, 0, LOGO_SIZE, LOGO_SIZE, 20, 20);
        painter.drawPixmap(symbol, white);
        return logo;
    }

    QPixmap retroGitLogo(qreal pixelRatio)
    {
        QPixmap logo = QPixmap(":/bugshare/gui/images/retrogit.png").scaled(QSize(LOGO_SIZE, LOGO_SIZE) * pixelRatio, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        logo.setDevicePixelRatio(pixelRatio);
        return logo;
    }
    const char* const GRAPH_WIDTH_SETTING = "bugshare/commitGraphWidth";
    const char* const ONLY_ISSUES_SETTING = "bugshare/onlyCommitsWithIssues";
}

BugShareCodeView::BugShareCodeView(QWidget* parent) : QWidget(parent)
{
    QLabel* label = new QLabel(tr("Repository:"), this);
    mRepository = new QComboBox(this);
    mRepository->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    mOpen = new QPushButton(tr("Open in RetroGit"), this);
    mShare = new QPushButton(tr("Share with subscribers"), this);
    mShare->setToolTip(tr("Tells everybody who receives the project which repository belongs to it."));
    mOnlyIssues = new QCheckBox(tr("Only commits with issues"), this);
    mOnlyIssues->setChecked(BugShareSettings::settings().value(ONLY_ISSUES_SETTING).toBool());
    mBar = new QWidget(this);
    QHBoxLayout* bar = new QHBoxLayout(mBar);
    bar->setContentsMargins(0, 0, 0, 0);
    bar->addWidget(label);
    bar->addWidget(mRepository);
    bar->addWidget(mOpen);
    bar->addWidget(mShare);
    bar->addStretch();
    bar->addWidget(mOnlyIssues);

    mTable = new QTableWidget(0, ColumnCount, this);
    mTable->setHorizontalHeaderLabels({tr("Graph"), tr("Commit"), tr("Issues"), tr("Author"), tr("Date"), tr("Hash")});
    mTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    mTable->setSelectionMode(QAbstractItemView::SingleSelection);
    mTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mTable->setWordWrap(false);
    mTable->verticalHeader()->hide();
    QHeaderView* header = mTable->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ColumnTitle, QHeaderView::Stretch);
    header->setSectionResizeMode(ColumnAuthor, QHeaderView::Interactive);
    mTable->setColumnWidth(ColumnAuthor, 130);
    header->setSectionResizeMode(ColumnGraph, QHeaderView::Interactive);
    mGraph = new BugShareCommitGraph(mTable);
    mTable->setItemDelegateForColumn(ColumnGraph, mGraph);
    connect(header, &QHeaderView::sectionResized, this, [this](int column, int, int width)
    {
        if (column == ColumnGraph && !mFittingGraph && width > 0) BugShareSettings::settings().setValue(GRAPH_WIDTH_SETTING, width);
    });
    mMessage = new QLabel(this);
    mMessage->setWordWrap(true);
    mMessage->setTextFormat(Qt::PlainText);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(mBar);
    layout->addWidget(mMessage);
    layout->addWidget(mTable, 1);
    mEmptyView = createEmptyView();
    layout->addWidget(mEmptyView, 1);

    connect(mRepository, QOverload<int>::of(&QComboBox::activated), this, [this](int index) { emit repositoryChosen(mRepository->itemData(index).toString()); });
    for (QPushButton* button : {mOpen, mEmptyOpen})
    {
        connect(button, &QPushButton::clicked, this, [this]() { emit openRequested(mRepositoryId.isEmpty() ? mMissingId : mRepositoryId, QString()); });
    }
    connect(mShare, &QPushButton::clicked, this, [this]() { emit repositoryChosen(mRepositoryId); });
    connect(mOnlyIssues, &QCheckBox::toggled, this, [this](bool checked)
    {
        BugShareSettings::settings().setValue(ONLY_ISSUES_SETTING, checked);
        showCommits();
    });
    mTable->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mTable, &QTableWidget::customContextMenuRequested, this, &BugShareCodeView::showMenu);
    connect(mTable, &QTableWidget::cellClicked, this, &BugShareCodeView::clickCell);
    connect(mTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int column)
    {
        if (column != ColumnIssues || mTable->item(row, column)->text().isEmpty()) emit openRequested(mRepositoryId, mTable->item(row, ColumnTitle)->data(ROLE_HASH).toString());
    });
}

// Has the same layout as the welcome page
QWidget* BugShareCodeView::createEmptyView()
{
    QWidget* view = new QWidget(this);
    mEmptyLogo = new QLabel(view);
    mEmptyLogo->setAlignment(Qt::AlignCenter);
    mEmptyTitle = new QLabel(view);
    QFont font = mEmptyTitle->font();
    font.setBold(true);
    font.setPointSize(20);
    mEmptyTitle->setFont(font);
    mEmptyTitle->setAlignment(Qt::AlignCenter);
    mEmptyTitle->setWordWrap(true);
    mEmptyText = new QLabel(view);
    mEmptyText->setTextFormat(Qt::PlainText); // Has names from others
    mEmptyText->setAlignment(Qt::AlignCenter);
    mEmptyText->setWordWrap(true);
    mEmptyText->setMaximumWidth(EMPTY_TEXT_WIDTH);
    mEmptyOpen = new QPushButton(tr("Open in RetroGit"), view);
    mEmptyOpen->setMinimumWidth(150);
    mInstall = new QPushButton(tr("Get RetroGit"), view);
    mInstall->setMinimumWidth(150);
    mInstall->setToolTip(tr("Opens %1 in the web browser").arg(RETROGIT_ADDRESS));
    connect(mInstall, &QPushButton::clicked, this, []() { QDesktopServices::openUrl(QUrl(RETROGIT_ADDRESS)); });

    QHBoxLayout* textLayout = new QHBoxLayout;
    textLayout->addStretch(1);
    textLayout->addWidget(mEmptyText, 100);
    textLayout->addStretch(1);
    QVBoxLayout* layout = new QVBoxLayout(view);
    layout->addStretch();
    layout->addWidget(mEmptyLogo);
    layout->addWidget(mEmptyTitle);
    layout->addLayout(textLayout);
    layout->addWidget(mEmptyOpen, 0, Qt::AlignCenter);
    layout->addWidget(mInstall, 0, Qt::AlignCenter);
    layout->addStretch();
    return view;
}

void BugShareCodeView::showEmpty(const QString& title, const QString& text, QPushButton* button)
{
    mTable->setVisible(title.isEmpty());
    mEmptyView->setVisible(!title.isEmpty());
    mEmptyTitle->setText(title);
    mEmptyText->setText(text);
    mEmptyText->setVisible(!text.isEmpty());
    for (QPushButton* other : {mEmptyOpen, mInstall}) other->setVisible(other == button);
    mEmptyLogo->setPixmap(button == mInstall ? retroGitLogo(devicePixelRatioF()) : codeLogo(devicePixelRatioF()));
}

void BugShareCodeView::setRepositories(const BugShareRepositories& repositories, const rsbugshare::BugShareProject& project, bool publishing)
{
    mInstalled = repositories.isFound();
    mLoaded = repositories.isLoaded();
    mOwner = BugShareRepositories::isOwner(project);
    const bool shared = !project.groupId.isNull();
    const QString choice = repositories.choice(project);
    const QString used = repositories.repositoryOf(project);
    const QString projectId = QString::fromStdString(project.repositoryId);
    const bool hasRepository = BugShareRepositories::hasSharedRepository(project);
    QString projectName = repositories.nameOf(projectId);
    if (projectName.isEmpty()) projectName = QString::fromStdString(project.repositoryName).simplified().left(100);
    if (projectName.isEmpty()) projectName = projectId.left(8);
    const bool missing = !mOwner && choice.isEmpty() && hasRepository && mLoaded && used.isEmpty();
    mMissingId = missing ? projectId : QString();
    mNoRepositoryTitle = tr("No repository");
    if (!mInstalled) mNoRepositoryText = tr("The code of this project is in the RetroGit repository \"%1\". Install the RetroGit plugin and restart RetroShare. Then you can subscribe to the repository and see its commits here.").arg(projectName);
    else if (missing)
    {
        mNoRepositoryTitle = tr("Subscribe to the repository");
        mNoRepositoryText = tr("The code of this project is in the RetroGit repository \"%1\". Subscribe to it in RetroGit to see the commits here. If RetroGit does not list it, it has not been received yet.").arg(projectName);
    }
    else if (!choice.isEmpty() && choice != BugShareRepositories::NO_REPOSITORY)
    {
        mNoRepositoryTitle = tr("Repository not available");
        mNoRepositoryText = tr("RetroGit does not have the chosen repository, or you are not subscribed to it any more. You can choose another one above.");
    }
    else if (!choice.isEmpty()) mNoRepositoryText = tr("You have chosen to use no repository for this project. Choose one above to see its commits here.");
    else if (mOwner) mNoRepositoryText = tr("Choose the RetroGit repository with the code of this project above. BugShare finds your repository by itself if it has the same name as the project.");
    else mNoRepositoryText = tr("The project owner has no repository set.");

    mShare->setVisible(mOwner && shared && !used.isEmpty() && used != projectId);
    mShare->setEnabled(!publishing);
    mRepository->setEnabled(!publishing);
    mRepository->setToolTip(!mOwner ? tr("The project owner chooses the repository. You can use another one, and only you see that.")
        : shared ? tr("RetroGit repository that belongs to this project. Everybody who receives the project sees your choice.")
        : tr("RetroGit repository that belongs to this project. The choice is shared with the project."));
    if (mRepository->view()->isVisible()) return; // The user is choosing
    const QSignalBlocker blocker(mRepository);
    mRepository->clear();
    const QString foundName = repositories.nameOf(repositories.foundRepository(project));
    QString automatic = foundName.isEmpty() ? tr("Automatic (none found)") : tr("Automatic (%1)").arg(foundName);
    if (!mOwner && !projectId.isEmpty()) automatic = tr("From the project (%1)").arg(hasRepository ? projectName : tr("none"));
    mRepository->addItem(automatic, QString());
    if (mOwner) mRepository->addItem(tr("No repository"), QString::fromLatin1(BugShareRepositories::NO_REPOSITORY));
    for (const bool own : {true, false})
    {
        for (const BugShareRepositories::Repository& repository : repositories.repositories())
        {
            if (repository.own == own) mRepository->addItem(own ? repository.name : tr("%1 (subscribed)").arg(repository.name), repository.id);
        }
    }
    int index = mRepository->findData(choice);
    if (index < 0)
    {
        mRepository->addItem(mLoaded ? tr("Repository not available") : tr("Loading..."), choice);
        index = mRepository->count() - 1;
    }
    mRepository->setCurrentIndex(index);
}

void BugShareCodeView::setCommits(const QString& repositoryId, const QString& projectKey, const BugShareRepositories::Commits& commits, const QHash<QString, QString>& summaries, const QString& filter)
{
    mRepositoryId = repositoryId;
    mProjectKey = projectKey;
    mCommits = commits;
    mSummaries = summaries;
    mFilter = filter;
    showCommits();
}

void BugShareCodeView::showCommits()
{
    const int position = mTable->verticalScrollBar()->value();
    const QTableWidgetItem* current = mTable->currentItem();
    const QString selected = current ? mTable->item(current->row(), ColumnTitle)->data(ROLE_HASH).toString() : QString();
    mTable->setRowCount(0);
    const QStringList known = mSummaries.keys();
    bool anyIssue = false;
    for (const BugShareRepositories::Commit& commit : mCommits.list)
    {
        QStringList issues;
        for (const QString& written : commit.issues)
        {
            const QString key = BugShareRepositories::knownKey(written, known);
            if (!key.isEmpty() && !issues.contains(key)) issues.append(key);
        }
        anyIssue = anyIssue || !issues.isEmpty();
        if (mOnlyIssues->isChecked() && issues.isEmpty()) continue;
        const QStringList values = {QString(), commit.title, issues.join(", "), commit.author, QLocale().toString(commit.time.date(), "d MMM yyyy"), commit.hash.left(8)};
        if (!mFilter.isEmpty() && !(values.mid(ColumnTitle).join(" ") + " " + commit.hash).contains(mFilter, Qt::CaseInsensitive)) continue;
        const int row = mTable->rowCount();
        mTable->insertRow(row);
        for (int column = 0; column < values.size(); ++column) mTable->setItem(row, column, new QTableWidgetItem(values[column]));
        mTable->item(row, ColumnTitle)->setData(ROLE_HASH, commit.hash);
        mTable->item(row, ColumnDate)->setToolTip(QLocale().toString(commit.time, QLocale::ShortFormat));
        mTable->item(row, ColumnTitle)->setToolTip("<p>" + commit.title.toHtmlEscaped() + "</p><p>" + tr("Double-click to open the commit in RetroGit.") + "</p>");
        if (!issues.isEmpty())
        {
            QTableWidgetItem* item = mTable->item(row, ColumnIssues);
            item->setData(ROLE_ISSUES, issues);
            QFont font = mTable->font();
            font.setUnderline(true);
            item->setFont(font);
            QString toolTip;
            for (const QString& key : issues) toolTip += "<p>" + (key + " " + mSummaries.value(key)).toHtmlEscaped() + "</p>";
            item->setToolTip(toolTip);
        }
        if (commit.hash == selected) mTable->selectRow(row);
    }
    // Without all commits the lines would connect the wrong ones
    showGraph(mFilter.isEmpty() && !mOnlyIssues->isChecked());
    mTable->doItemsLayout();
    mTable->verticalScrollBar()->setValue(position);

    mBar->setVisible(mInstalled);
    if (!mInstalled) showEmpty(tr("Install RetroGit"), mNoRepositoryText, mInstall);
    else if (!mLoaded || (!mRepositoryId.isEmpty() && !mCommits.loaded)) showEmpty(tr("Loading commits..."));
    else if (mRepositoryId.isEmpty()) showEmpty(mNoRepositoryTitle, mNoRepositoryText, mMissingId.isEmpty() ? nullptr : mEmptyOpen);
    else if (!mCommits.readable) showEmpty(tr("Repository not downloaded"), tr("RetroGit has not downloaded this repository yet. Open it in RetroGit and clone it."), mEmptyOpen);
    else if (mCommits.list.isEmpty()) showEmpty(tr("No commits yet"), tr("The commits appear here as soon as the repository has some."));
    else if (mTable->rowCount() > 0) showEmpty(QString());
    else if (!mFilter.isEmpty()) showEmpty(tr("No commits found"), tr("No commit matches your search."));
    else if (!mOwner) showEmpty(tr("No commits with issues"), tr("No commit mentions an issue of this project yet."));
    else showEmpty(tr("No commits with issues"), tr("Write a key such as %1-1 in a commit message to link the commit to the issue.").arg(mProjectKey));
    // A short note above the commits
    mMessage->setText(tr("No commit mentions an issue yet. Write a key such as %1-1 in a commit message to link the commit to the issue.").arg(mProjectKey));
    mMessage->setVisible(mOwner && !anyIssue && mTable->rowCount() > 0);
    mOpen->setEnabled(!mRepositoryId.isEmpty() || !mMissingId.isEmpty());
    mOnlyIssues->setEnabled(!mCommits.list.isEmpty());
}

// Leaves room for the messages while an issue is open beside the commits
void BugShareCodeView::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    for (const int column : {ColumnAuthor, ColumnHash}) mTable->setColumnHidden(column, width() < NARROW_WIDTH);
}

void BugShareCodeView::showGraph(bool shown)
{
    // The first version of RetroGit's link does not tell the parents
    bool anyParent = false;
    for (const BugShareRepositories::Commit& commit : mCommits.list) anyParent = anyParent || !commit.parents.isEmpty();
    mGraph->setCommits(shown && anyParent ? mCommits.list : QList<BugShareRepositories::Commit>());
    mFittingGraph = true;
    mTable->setColumnHidden(ColumnGraph, !shown || !anyParent);
    if (shown && anyParent)
    {
        const int width = BugShareSettings::settings().value(GRAPH_WIDTH_SETTING).toInt();
        const int titleWidth = mTable->fontMetrics().horizontalAdvance(tr("Graph")) + 16;
        mTable->setColumnWidth(ColumnGraph, width > 0 ? width : qMax(titleWidth, mGraph->preferredWidth()));
    }
    mFittingGraph = false;
}

void BugShareCodeView::clickCell(int row, int column)
{
    if (column != ColumnIssues) return;
    const QStringList issues = mTable->item(row, column)->data(ROLE_ISSUES).toStringList();
    if (issues.size() == 1) emit issueClicked(issues.first());
    if (issues.size() < 2) return;
    QMenu* menu = new QMenu(mTable);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    addIssues(menu, row, "%1");
    menu->popup(mTable->viewport()->mapToGlobal(mTable->visualItemRect(mTable->item(row, column)).bottomLeft()));
}

void BugShareCodeView::addIssues(QMenu* menu, int row, const QString& format)
{
    for (const QString& key : mTable->item(row, ColumnIssues)->data(ROLE_ISSUES).toStringList())
    {
        const QString text = key + "  " + mSummaries.value(key).left(60).replace("&", "&&");
        connect(menu->addAction(format.arg(text)), &QAction::triggered, this, [this, key]() { emit issueClicked(key); });
    }
}

QMenu* BugShareCodeView::createCommitMenu(const BugShareRepositories::Commit& commit, QWidget* parent, const std::function<void()>& open)
{
    QMenu* menu = new QMenu(parent);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    connect(menu->addAction(tr("Open commit in RetroGit")), &QAction::triggered, parent, open);
    menu->setDefaultAction(menu->actions().first()); // Same as a double click
    connect(menu->addAction(tr("Copy hash")), &QAction::triggered, parent, [commit]() { QApplication::clipboard()->setText(commit.hash); });
    connect(menu->addAction(tr("Copy title")), &QAction::triggered, parent, [commit]() { QApplication::clipboard()->setText(commit.title); });
    return menu;
}

void BugShareCodeView::showMenu(const QPoint& position)
{
    const QTableWidgetItem* item = mTable->itemAt(position);
    if (!item) return;
    const QString hash = mTable->item(item->row(), ColumnTitle)->data(ROLE_HASH).toString();
    for (const BugShareRepositories::Commit& commit : mCommits.list)
    {
        if (commit.hash != hash) continue;
        // The list can change while the menu is open
        const QString repositoryId = mRepositoryId;
        QMenu* menu = createCommitMenu(commit, mTable, [this, repositoryId, hash]() { emit openRequested(repositoryId, hash); });
        if (!mTable->item(item->row(), ColumnIssues)->text().isEmpty()) menu->addSeparator();
        addIssues(menu, item->row(), tr("Open issue %1"));
        menu->popup(mTable->viewport()->mapToGlobal(position));
        return;
    }
}
