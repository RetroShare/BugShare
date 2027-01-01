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
#include "BugShareActivityView.h"
#include "BugShareAvatars.h"
#include "BugShareBoard.h"
#include "BugShareCodeView.h"
#include "BugShareColors.h"
#include "BugShareExchange.h"
#include "BugShareFile.h"
#include "BugShareIndicators.h"
#include "BugShareIssueDialog.h"
#include "BugShareIssuePanel.h"
#include "BugShareIssueWindow.h"
#include "BugShareLabels.h"
#include "BugShareLink.h"
#include "BugShareNavigation.h"
#include "BugShareNoticeBar.h"
#include "BugShareProjectDialog.h"
#include "BugShareRepositories.h"
#include "BugShareSettings.h"
#include "BugShareSettingsDialog.h"
#include "BugShareSharing.h"
#include "BugShareStatusColorsDialog.h"
#include "BugShareTimeline.h"
#include "BugShareUserNotify.h"
#include <QButtonGroup>
#include <QCheckBox>
#include <QCollator>
#include <QDateTime>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidgetAction>
#include <retroshare/rsgxscircles.h>
#include <retroshare/rsidentity.h>
#include <gui/MainWindow.h>
#include <algorithm>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace
{
    // Columns of the Issues view
    enum Column { ColumnType, ColumnKey, ColumnSummary, ColumnPriority, ColumnStatus, ColumnAssignee, ColumnReporter, ColumnLabels, ColumnCreated, ColumnUpdated, ColumnDue, ColumnCount };
    const int ROLE_IDENTITY_ID = Qt::UserRole + 1;
    const int MAX_COMMENT_LENGTH = 20000;
    const char* const PROJECTS_FILE = "bugshare_projects.json";

    // Names of the columns in the settings, in the same order
    const char* const COLUMN_NAMES[ColumnCount] = {"type", "key", "summary", "priority", "status", "assignee", "reporter", "labels", "created", "updated", "due"};

    QString columnWidthSetting(int column)
    {
        return "bugshare/columnWidths/" + QString::fromLatin1(COLUMN_NAMES[column]);
    }

    // Columns that the user can show or hide
    struct OptionalColumn
    {
        Column column;
        const char* setting;
        bool shown; // Until the user changes it
    };
    const OptionalColumn OPTIONAL_COLUMNS[] = {
        {ColumnReporter, "bugshare/columns/reporter", true},
        {ColumnCreated, "bugshare/columns/created", false},
        {ColumnUpdated, "bugshare/columns/updated", false},
        {ColumnDue, "bugshare/columns/due", false}
    };

    QString dateText(const QDate& date)
    {
        return date.isValid() ? QLocale().toString(date, "d MMM yyyy") : QString();
    }

    // The local day of a stored time
    QString dayText(const QString& time)
    {
        return dateText(QDateTime::fromString(time, Qt::ISODate).toLocalTime().date());
    }

    struct SortValue
    {
        bool empty = false;
        qint64 number = 0; // Goes before the text
        QString text;
    };

    SortValue sortValue(const BugShareIssue& issue, int column)
    {
        SortValue value;
        // Values that this version does not know go behind the others
        const auto setPosition = [&value](const QStringList& values, const QString& text)
        {
            const int position = values.indexOf(text);
            value.number = position < 0 ? values.size() : position;
            value.text = text;
        };
        const auto setText = [&value](const QString& text)
        {
            value.text = text;
            value.empty = text.isEmpty();
        };
        const auto setTime = [&value](const QString& text)
        {
            const QDateTime time = QDateTime::fromString(text, Qt::ISODate);
            value.empty = !time.isValid();
            if (time.isValid()) value.number = time.toMSecsSinceEpoch();
        };
        switch (column)
        {
        case ColumnType: setPosition(BugShareIssue::types(), issue.type); break;
        case ColumnSummary: setText(issue.summary); break;
        case ColumnPriority: setPosition(BugShareIssue::priorities(), issue.priority); break;
        case ColumnStatus: setPosition(BugShareIssue::statuses(), issue.status); break;
        case ColumnAssignee: setText(issue.assigneeName()); break;
        case ColumnReporter: setText(issue.reporterName()); break;
        case ColumnLabels: setText(issue.labels); break;
        case ColumnCreated: setTime(issue.created); break;
        case ColumnUpdated: setTime(issue.updated); break;
        case ColumnDue:
            value.empty = !issue.dueDate.isValid();
            value.number = issue.dueDate.toJulianDay();
            break;
        default: // The number of the key, so that 10 comes after 9
            value.number = issue.keyNumber();
            if (value.number == 0) value.number = std::numeric_limits<int>::max();
            value.text = issue.key;
            break;
        }
        return value;
    }

    // Issues without a value are last in both directions, and equal ones are in the order of their keys
    QList<BugShareIssue> sorted(const QList<BugShareIssue>& issues, int column, Qt::SortOrder order)
    {
        struct Entry
        {
            SortValue value;
            SortValue key;
            BugShareIssue issue;
        };
        std::vector<Entry> entries;
        for (const BugShareIssue& issue : issues) entries.push_back({sortValue(issue, column), sortValue(issue, ColumnKey), issue});
        QCollator collator;
        collator.setCaseSensitivity(Qt::CaseInsensitive);
        const auto compare = [&collator](const SortValue& a, const SortValue& b)
        {
            if (a.number != b.number) return a.number < b.number ? -1 : 1;
            return collator.compare(a.text, b.text);
        };
        std::stable_sort(entries.begin(), entries.end(), [&compare, order](const Entry& a, const Entry& b)
        {
            if (a.value.empty != b.value.empty) return b.value.empty;
            const int result = a.value.empty ? 0 : compare(a.value, b.value);
            if (result != 0) return order == Qt::AscendingOrder ? result < 0 : result > 0;
            return compare(a.key, b.key) < 0;
        });
        QList<BugShareIssue> result;
        for (const Entry& entry : entries) result.append(entry.issue);
        return result;
    }

    QString projectText(const rsbugshare::BugShareProject& project)
    {
        return QString::fromStdString(project.key + "  " + project.name);
    }

    QString idText(const RsGxsGroupId& id)
    {
        return id.isNull() ? QString() : QString::fromStdString(id.toStdString());
    }

    // The first of the identities that belongs to the user, or a null ID
    RsGxsId firstOwnId(const QList<RsGxsId>& ids)
    {
        for (const RsGxsId& id : ids)
        {
            if (rsIdentity && !id.isNull() && rsIdentity->isOwnId(id)) return id;
        }
        return RsGxsId();
    }

    QString issueName(const BugShareIssue& issue)
    {
        return issue.projectId + "/" + issue.key;
    }

    RsGxsId toId(const QString& id)
    {
        return id.isEmpty() ? RsGxsId() : RsGxsId(id.toStdString());
    }

    // A comment or change that happens now
    BugShareActivity newActivity(const RsGxsId& author, const QString& comment = QString())
    {
        BugShareActivity activity;
        if (!author.isNull()) activity.authorId = QString::fromStdString(author.toStdString());
        activity.author = BugShareIssue::identityName(activity.authorId);
        activity.time = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        activity.comment = comment;
        return activity;
    }

    // Says who can receive the project
    QString receiversText(const rsbugshare::BugShareProject& project)
    {
        if (project.distribution == RsGxsCircleType::EXTERNAL) return BugSharePage::tr("Only the members of the chosen circle can receive it.");
        if (project.distribution == RsGxsCircleType::NODES_GROUP) return BugSharePage::tr("Only the friends in the chosen node group can receive it.");
        return BugSharePage::tr("Friends and their friends can receive it.");
    }

    void setDistribution(rsbugshare::BugShareProject& project, const rsbugshare::BugShareProject& chosen)
    {
        project.distribution = chosen.distribution;
        project.circleId = chosen.circleId;
        project.nodeGroupId = chosen.nodeGroupId;
    }

    // The changes that the former owner has made to issues of others stay valid
    void setOwner(rsbugshare::BugShareProject& project, const RsGxsId& ownerId)
    {
        if (!project.ownerId.isNull()) project.formerOwnerIds.insert(project.ownerId);
        project.formerOwnerIds.erase(ownerId);
        project.ownerId = ownerId;
    }

    // The identities whose issues and changes RetroShare sends, or none if there is no restriction
    std::set<RsGxsId> circleMembers(const rsbugshare::BugShareProject& project)
    {
        RsGxsCircleDetails circle;
        if (project.shared && project.distribution == RsGxsCircleType::EXTERNAL && rsGxsCircles && rsGxsCircles->getCircleDetails(project.circleId, circle)) return circle.mAllowedGxsIds;
        return std::set<RsGxsId>();
    }

    bool matches(const BugShareIssue& issue, const QString& search)
    {
        const QString text = issue.key + " " + issue.summary + " " + BugShareIssue::displayName(issue.status) + " " + issue.labels;
        for (const QString& value : {text, issue.description, issue.assigneeName(), issue.reporterName()})
        {
            if (value.contains(search, Qt::CaseInsensitive)) return true;
        }
        return false;
    }

    QHash<QString, QColor> toColors(const std::map<std::string, std::string>& values)
    {
        QHash<QString, QColor> colors;
        for (const auto& value : values)
        {
            const QColor color(QString::fromStdString(value.second));
            if (color.isValid()) colors.insert(QString::fromStdString(value.first).toLower(), color);
        }
        return colors;
    }

    void clearLayout(QLayout* layout)
    {
        while (QLayoutItem* item = layout->takeAt(0))
        {
            if (item->widget())
            {
                item->widget()->hide();
                item->widget()->deleteLater(); // It can be the button that was clicked
            }
            delete item;
        }
    }

    QToolButton* createIconButton(const QString& icon, const QString& toolTip, QWidget* parent)
    {
        QToolButton* button = new QToolButton(parent);
        button->setAutoRaise(true);
        button->setIcon(QIcon(icon));
        button->setIconSize(QSize(18, 18));
        button->setToolTip(toolTip);
        return button;
    }

    // A heading above the rows of the navigation, in line with their icons
    QWidget* createNavigationHeading(const QString& text, QWidget* parent)
    {
        BugShareNavigationLabel* heading = new BugShareNavigationLabel(BugShareNavigationLabel::Heading, text, parent);
        QWidget* row = new QWidget(parent);
        QHBoxLayout* layout = new QHBoxLayout(row);
        layout->setContentsMargins(10, 14, 10, 4);
        layout->addWidget(heading);
        return row;
    }

    // Restores the splitter from the settings and saves it whenever the user moves it
    void rememberSplitter(QSplitter* splitter, const QString& name)
    {
        splitter->restoreState(BugShareSettings::settings().value(name).toByteArray());
        QObject::connect(splitter, &QSplitter::splitterMoved, splitter, [splitter, name]() { BugShareSettings::settings().setValue(name, splitter->saveState()); });
    }
}

BugSharePage::BugSharePage(QWidget* parent) : MainPage(parent)
{
    setPageName(tr("BugShare"));
    setHelpText(tr("Decentralized bug tracking for your RetroShare profile."));
    mRepositories = new BugShareRepositories(this);

    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(createNavigation());
    splitter->addWidget(createContent());
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({220, 900});
    rememberSplitter(splitter, "bugshare/mainSplitter");
    // A thin line, also in the styles where both sides have the same color. After the settings, which contain the width too.
    splitter->setObjectName("bugshareSplitter");
    splitter->setStyleSheet("QSplitter#bugshareSplitter::handle { background: rgba(127, 127, 127, 90); image: none; margin: 0; padding: 0; }");
    splitter->setHandleWidth(1);
    QHBoxLayout* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(splitter);

    loadProjects();
    showProjectButtons();
    closeProject();

    mExchange = new BugShareExchange(this);
    connect(mExchange, &BugShareExchange::loaded, this, &BugSharePage::showLoaded);
    connect(BugShareLabels::instance(), &BugShareLabels::colorChosen, this, &BugSharePage::shareLabelColors);
    connect(mRepositories, &BugShareRepositories::changed, this, &BugSharePage::showRepositories);
    mLink = new BugShareLink(this);
    // RetroShare can load RetroGit after BugShare
    QTimer::singleShot(0, this, &BugSharePage::showRepositories);
}

BugSharePage::~BugSharePage()
{
    delete mLink.data();
    for (const QPointer<BugShareIssueWindow>& window : mWindows) delete window.data();
}

QWidget* BugSharePage::createNavigation()
{
    QFrame* navigation = new QFrame(this);
    navigation->setMinimumWidth(200);
    QVBoxLayout* layout = new QVBoxLayout(navigation);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(2);

    QLabel* brandIcon = new QLabel(navigation);
    brandIcon->setPixmap(QPixmap(":/bugshare/gui/images/bugshare-logo.png").scaled(22, 22, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    QLabel* brand = new QLabel(tr("BugShare"), navigation);
    QFont brandFont = brand->font();
    brandFont.setBold(true);
    brandFont.setPointSize(14);
    brand->setFont(brandFont);
    QToolButton* createButton = createIconButton(":/bugshare/gui/images/project-create.png", tr("Create project"), navigation);
    connect(createButton, &QToolButton::clicked, this, &BugSharePage::createProject);
    QToolButton* settingsButton = createIconButton(":/bugshare/gui/images/settings.png", tr("Settings"), navigation);
    connect(settingsButton, &QToolButton::clicked, this, &BugSharePage::editSettings);
    QHBoxLayout* brandLayout = new QHBoxLayout;
    brandLayout->setContentsMargins(10, 4, 4, 4);
    brandLayout->setSpacing(8);
    brandLayout->addWidget(brandIcon);
    brandLayout->addWidget(brand);
    brandLayout->addStretch();
    QHBoxLayout* buttonLayout = new QHBoxLayout;
    buttonLayout->setSpacing(0);
    buttonLayout->addWidget(settingsButton);
    buttonLayout->addWidget(createButton);
    brandLayout->addLayout(buttonLayout);
    layout->addLayout(brandLayout);
    // The title must not be cut off with a large font
    navigation->setMinimumWidth(qMax(200, brandLayout->minimumSize().width() + 16));

    // Shown while a project is open
    mProjectNavigation = new QWidget(navigation);
    QVBoxLayout* projectLayout = new QVBoxLayout(mProjectNavigation);
    projectLayout->setContentsMargins(0, 0, 0, 0);
    projectLayout->setSpacing(2);
    mBack = new BugShareNavigationItem(tr("All projects"), mProjectNavigation);
    mBack->setSymbol(":/bugshare/gui/images/nav-back.png");
    connect(mBack, &BugShareNavigationItem::clicked, this, &BugSharePage::closeProject);
    projectLayout->addWidget(mBack);

    mProjectTile = new BugShareProjectTile(32, mProjectNavigation);
    mProjectName = new BugShareNavigationLabel(BugShareNavigationLabel::Title, QString(), mProjectNavigation);
    mProjectInfo = new BugShareNavigationLabel(BugShareNavigationLabel::Muted, QString(), mProjectNavigation);
    mEditProject = createIconButton(":/bugshare/gui/images/project-edit.png", tr("Edit project"), mProjectNavigation);
    connect(mEditProject, &QToolButton::clicked, this, &BugSharePage::editProject);
    QVBoxLayout* namesLayout = new QVBoxLayout;
    namesLayout->setSpacing(0);
    namesLayout->addWidget(mProjectName);
    namesLayout->addWidget(mProjectInfo);
    QHBoxLayout* headerLayout = new QHBoxLayout;
    headerLayout->setContentsMargins(10, 10, 4, 0);
    headerLayout->setSpacing(10);
    headerLayout->addWidget(mProjectTile);
    headerLayout->addLayout(namesLayout, 1);
    headerLayout->addWidget(mEditProject);
    projectLayout->addLayout(headerLayout);

    projectLayout->addWidget(createNavigationHeading(tr("PLANNING"), mProjectNavigation));
    mViewButtons = new QButtonGroup(this);
    const auto addView = [this](QVBoxLayout* itemLayout, View view, const QString& text, const QString& symbol)
    {
        BugShareNavigationItem* item = new BugShareNavigationItem(text, mProjectNavigation);
        item->setSymbol(symbol);
        item->setCheckable(true);
        mViewButtons->addButton(item, view);
        itemLayout->addWidget(item);
        connect(item, &BugShareNavigationItem::clicked, this, [this, view]()
        {
            if (view != mView && !leaveIssue())
            {
                mViewButtons->button(mView)->setChecked(true);
                return;
            }
            if (view == ViewCode) mRepositories->update(); // Commits can have been made outside of RetroGit
            showView(view);
        });
        return item;
    };
    addView(projectLayout, ViewTimeline, tr("Timeline"), ":/bugshare/gui/images/nav-timeline.png");
    addView(projectLayout, ViewBoard, tr("Board"), ":/bugshare/gui/images/nav-board.png");
    mIssuesItem = addView(projectLayout, ViewIssues, tr("Issues"), ":/bugshare/gui/images/nav-issues.png");

    // Only with the RetroGit plugin
    mDevelopment = new QWidget(mProjectNavigation);
    QVBoxLayout* developmentLayout = new QVBoxLayout(mDevelopment);
    developmentLayout->setContentsMargins(0, 0, 0, 0);
    developmentLayout->setSpacing(2);
    developmentLayout->addWidget(createNavigationHeading(tr("DEVELOPMENT"), mDevelopment));
    addView(developmentLayout, ViewCode, tr("Code"), ":/bugshare/gui/images/nav-code.png");
    mDevelopment->hide();
    projectLayout->addWidget(mDevelopment);

    // Only for the projects of others
    mSubscription = new QWidget(mProjectNavigation);
    QVBoxLayout* subscriptionLayout = new QVBoxLayout(mSubscription);
    subscriptionLayout->setContentsMargins(0, 0, 0, 0);
    subscriptionLayout->setSpacing(2);
    subscriptionLayout->addWidget(createNavigationHeading(tr("SUBSCRIPTION"), mSubscription));
    BugShareNavigationItem* unsubscribe = new BugShareNavigationItem(tr("Unsubscribe"), mSubscription);
    unsubscribe->setSymbol(":/bugshare/gui/images/nav-unsubscribe.png");
    connect(unsubscribe, &BugShareNavigationItem::clicked, this, &BugSharePage::unsubscribeProject);
    subscriptionLayout->addWidget(unsubscribe);
    projectLayout->addWidget(mSubscription);
    layout->addWidget(mProjectNavigation);

    // Shown while no project is open
    mProjectList = new QWidget(navigation);
    QVBoxLayout* listLayout = new QVBoxLayout(mProjectList);
    listLayout->setContentsMargins(0, 0, 0, 0);
    listLayout->setSpacing(2);
    listLayout->addWidget(createNavigationHeading(tr("YOUR PROJECTS"), mProjectList));
    mProjectListLayout = new QVBoxLayout;
    listLayout->addLayout(mProjectListLayout);
    layout->addWidget(mProjectList);

    layout->addWidget(createNavigationHeading(tr("OTHER PROJECTS"), navigation));
    QWidget* otherProjects = new QWidget(navigation);
    mOtherProjectsLayout = new QVBoxLayout(otherProjects);
    mOtherProjectsLayout->setContentsMargins(10, 0, 4, 0);
    QScrollArea* otherArea = new QScrollArea(navigation);
    otherArea->setFrameShape(QFrame::NoFrame);
    otherArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    otherArea->setWidgetResizable(true);
    otherArea->setWidget(otherProjects);
    // Some styles give every scroll area a border, which would also cut off the last project
    otherArea->setObjectName("otherProjects");
    otherArea->setStyleSheet("QScrollArea#otherProjects { border: none; padding: 0; margin: 0; }");
    layout->addWidget(otherArea, 1);
    layout->addStretch(); // Takes only the room that the list does not need
    mOtherProjectsArea = otherArea;
    showOtherProjects({});
    return navigation;
}

QWidget* BugSharePage::createContent()
{
    QWidget* content = new QWidget(this);
    QVBoxLayout* pageLayout = new QVBoxLayout(content);
    pageLayout->setContentsMargins(0, 0, 0, 0);

    mEmptyView = new QWidget(content);
    // White in the light styles, which sets the welcome page apart from the navigation
    mEmptyView->setBackgroundRole(QPalette::Base);
    mEmptyView->setAutoFillBackground(true);
    QVBoxLayout* emptyLayout = new QVBoxLayout(mEmptyView);
    emptyLayout->setAlignment(Qt::AlignCenter);
    QLabel* logo = new QLabel(mEmptyView);
    logo->setPixmap(QPixmap(":/bugshare/gui/images/bugshare-logo.png").scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation));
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
    mViewTitle = new QLabel(mProjectView);
    QFont titleFont = mViewTitle->font();
    titleFont.setBold(true);
    titleFont.setPointSize(18);
    mViewTitle->setFont(titleFont);
    mFilter = new QLineEdit(mProjectView);
    mFilter->setPlaceholderText(tr("Search issues"));
    connect(mFilter, &QLineEdit::textChanged, this, &BugSharePage::refresh);
    mShowHidden = BugShareSettingsDialog::showHiddenIssues();
    mColumns = new QPushButton(tr("Columns"), mProjectView);
    mColumns->setToolTip(tr("Choose the columns and the status colors of the list"));
    mMarkAllRead = new QPushButton(tr("Mark all as read"), mProjectView);
    mMarkAllRead->hide();
    connect(mMarkAllRead, &QPushButton::clicked, this, &BugSharePage::markAllRead);
    mNewIssue = new QPushButton(tr("New issue"), mProjectView);
    connect(mNewIssue, &QPushButton::clicked, this, &BugSharePage::newIssue);
    QHBoxLayout* toolbar = new QHBoxLayout;
    toolbar->addWidget(mViewTitle);
    toolbar->addStretch();
    toolbar->addWidget(mFilter);
    toolbar->addWidget(mColumns);
    toolbar->addWidget(mMarkAllRead);
    toolbar->addWidget(mNewIssue);
    projectLayout->addLayout(toolbar);

    createTable();
    createColumnMenu();
    connect(BugShareLabels::instance(), &BugShareLabels::colorsChanged, mTable->viewport(), static_cast<void (QWidget::*)()>(&QWidget::update));
    connect(BugShareAvatars::instance(), &BugShareAvatars::loaded, this, &BugSharePage::updateIdentity);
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
    mCode = new BugShareCodeView(mProjectView);
    mViews->addWidget(mCode);
    connect(mCode, &BugShareCodeView::repositoryChosen, this, &BugSharePage::chooseRepository);
    connect(mCode, &BugShareCodeView::openRequested, mRepositories, &BugShareRepositories::open);
    connect(mCode, &BugShareCodeView::issueClicked, this, &BugSharePage::switchIssue, Qt::QueuedConnection);

    // The issues above, and the comments and history of the open one below
    mActivity = new BugShareActivityView(mProjectView);
    mActivity->hide();
    connect(mActivity, &BugShareActivityView::commentRequested, this, [this]() { addComment(mActivity, mPanel->originalIssue()); });
    connect(mActivity, &BugShareActivityView::commitClicked, this, [this](const QString& hash) { openCommit(mPanel->originalIssue(), hash); });
    QSplitter* activitySplitter = new QSplitter(Qt::Vertical, mProjectView);
    activitySplitter->setChildrenCollapsible(false);
    activitySplitter->addWidget(mViews);
    activitySplitter->addWidget(mActivity);
    activitySplitter->setStretchFactor(0, 1);
    activitySplitter->setStretchFactor(1, 0);
    activitySplitter->setSizes({420, 280});
    rememberSplitter(activitySplitter, "bugshare/activitySplitter");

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
    connect(mPanel, &BugShareIssuePanel::deleteRequested, this, [this]() { deleteIssue(mPanel->originalIssue(), this); });
    connect(mPanel, &BugShareIssuePanel::unhideRequested, this, [this]() { unhideIssue(mPanel->originalIssue()); });
    connect(mPanel, &BugShareIssuePanel::closeRequested, this, [this]() { if (leaveIssue()) closeIssue(); });

    QSplitter* issueSplitter = new QSplitter(Qt::Horizontal, mProjectView);
    issueSplitter->setChildrenCollapsible(false);
    issueSplitter->addWidget(activitySplitter);
    issueSplitter->addWidget(mPanelArea);
    issueSplitter->setStretchFactor(0, 1);
    issueSplitter->setStretchFactor(1, 0);
    issueSplitter->setSizes({560, 340});
    rememberSplitter(issueSplitter, "bugshare/issueSplitter");
    projectLayout->addWidget(issueSplitter, 1);
    pageLayout->addWidget(mProjectView, 1);

    mNoticeBar = new BugShareNoticeBar(content);
    connect(mNoticeBar, &BugShareNoticeBar::closeRequested, this, [this]()
    {
        mNotices.clear();
        mNoticeBar->setNotices(mNotices);
    });
    // Queued, because leaving a modified bug opens a message box
    connect(mNoticeBar, &BugShareNoticeBar::issueClicked, this, &BugSharePage::openNotice, Qt::QueuedConnection);
    QHBoxLayout* noticeLayout = new QHBoxLayout;
    noticeLayout->setContentsMargins(9, 0, 9, 6);
    noticeLayout->addWidget(mNoticeBar);
    pageLayout->addLayout(noticeLayout);
    return content;
}

void BugSharePage::createTable()
{
    mTable = new QTableWidget(0, ColumnCount, mProjectView);
    mTable->setHorizontalHeaderLabels({tr("Type"), tr("Key"), tr("Summary"), tr("Priority"), tr("Status"), tr("Assignee"), tr("Reporter"), tr("Labels"), tr("Created date"), tr("Updated date"), tr("Due date")});
    mTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    mTable->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mTable, &QTableWidget::customContextMenuRequested, this, &BugSharePage::showIssueMenu);
    mTable->viewport()->installEventFilter(this);
    mTable->setSelectionMode(QAbstractItemView::SingleSelection);
    mTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mTable->horizontalHeader()->setStretchLastSection(true);
    mTable->setIconSize(QSize(20, 20));
    mTable->setItemDelegateForColumn(ColumnStatus, new BugShareStatusDelegate(mTable));
    mTable->setItemDelegateForColumn(ColumnPriority, new BugSharePriorityDelegate(mTable));
    mTable->setItemDelegateForColumn(ColumnLabels, new BugShareLabelDelegate(mTable));
    mTable->ensurePolished(); // The style can change the font
    mTable->setColumnWidth(ColumnStatus, qMax(mTable->columnWidth(ColumnStatus), BugShareIndicators::statusWidth(mTable->font())));
    mTable->setColumnWidth(ColumnPriority, 90);
    mTable->setColumnWidth(ColumnSummary, 260);
    for (const int column : {ColumnAssignee, ColumnReporter}) mTable->setColumnWidth(column, 140);
    // Bold like the unread issues, and with some room for the margins
    QFont bold = mTable->font();
    bold.setBold(true);
    const int dateWidth = QFontMetrics(bold).boundingRect(dateText(QDate(2026, 9, 30))).width() + 20;
    for (const int column : {ColumnCreated, ColumnUpdated, ColumnDue}) mTable->setColumnWidth(column, qMax(mTable->columnWidth(column), dateWidth));

    restoreColumnWidths();
    connect(mTable->horizontalHeader(), &QHeaderView::sectionResized, this, &BugSharePage::saveColumnWidth);

    // The page sorts the issues itself, because the values of some columns are not in alphabetical order
    int sortColumn = ColumnKey;
    const QString sortName = BugShareSettings::settings().value("bugshare/sortColumn").toString();
    for (int column = 0; column < ColumnCount; ++column)
    {
        if (sortName == QLatin1String(COLUMN_NAMES[column])) sortColumn = column;
    }
    QHeaderView* header = mTable->horizontalHeader();
    header->setSectionsClickable(true);
    header->setSortIndicator(sortColumn, BugShareSettings::settings().value("bugshare/sortDescending").toBool() ? Qt::DescendingOrder : Qt::AscendingOrder);
    header->setSortIndicatorShown(true);
    connect(header, &QHeaderView::sortIndicatorChanged, this, &BugSharePage::saveSorting);

    restoreColumnOrder();
    header->setSectionsMovable(true);
    connect(header, &QHeaderView::sectionMoved, this, &BugSharePage::saveColumnOrder);
}

void BugSharePage::restoreColumnWidths()
{
    for (int column = 0; column < ColumnCount; ++column)
    {
        const int width = BugShareSettings::settings().value(columnWidthSetting(column)).toInt();
        if (width > 0) mTable->setColumnWidth(column, width);
    }
}

void BugSharePage::saveColumnWidth(int column, int, int width)
{
    // The last column fills the rest of the list, so its width is not the choice of the user
    const QHeaderView* header = mTable->horizontalHeader();
    bool last = true;
    for (int position = header->visualIndex(column) + 1; position < ColumnCount; ++position)
    {
        if (!header->isSectionHidden(header->logicalIndex(position))) last = false;
    }
    if (width > 0 && !last && column < ColumnCount) BugShareSettings::settings().setValue(columnWidthSetting(column), width);
}

// Columns that the settings do not know stay behind the others
void BugSharePage::restoreColumnOrder()
{
    QHeaderView* header = mTable->horizontalHeader();
    int position = 0;
    for (const QString& name : BugShareSettings::settings().value("bugshare/columnOrder").toStringList())
    {
        for (int column = 0; column < ColumnCount; ++column)
        {
            if (name != QLatin1String(COLUMN_NAMES[column]) || header->visualIndex(column) < position) continue;
            header->moveSection(header->visualIndex(column), position++);
        }
    }
}

void BugSharePage::saveColumnOrder()
{
    QStringList names;
    for (int position = 0; position < ColumnCount; ++position) names.append(QString::fromLatin1(COLUMN_NAMES[mTable->horizontalHeader()->logicalIndex(position)]));
    BugShareSettings::settings().setValue("bugshare/columnOrder", names);
}

void BugSharePage::saveSorting(int column, Qt::SortOrder order)
{
    if (column < 0 || column >= ColumnCount) return;
    BugShareSettings::settings().setValue("bugshare/sortColumn", QString::fromLatin1(COLUMN_NAMES[column]));
    BugShareSettings::settings().setValue("bugshare/sortDescending", order == Qt::DescendingOrder);
    refresh();
}

// Lets the user show or hide the optional columns. The menu stays open, so that several can be changed at once.
void BugSharePage::createColumnMenu()
{
    QMenu* menu = new QMenu(mColumns);
    QWidget* boxes = new QWidget(menu);
    QVBoxLayout* layout = new QVBoxLayout(boxes);
    for (const OptionalColumn& optional : OPTIONAL_COLUMNS)
    {
        const int column = optional.column;
        const QString setting = QString::fromLatin1(optional.setting);
        const bool shown = BugShareSettings::settings().value(setting, optional.shown).toBool();
        mTable->setColumnHidden(column, !shown);
        QCheckBox* box = new QCheckBox(mTable->horizontalHeaderItem(column)->text(), boxes);
        box->setChecked(shown);
        connect(box, &QCheckBox::toggled, this, [this, column, setting](bool checked)
        {
            mTable->setColumnHidden(column, !checked);
            BugShareSettings::settings().setValue(setting, checked);
            // A hidden column can not show that the list is sorted by it
            QHeaderView* header = mTable->horizontalHeader();
            if (!checked && header->sortIndicatorSection() == column) header->setSortIndicator(ColumnKey, Qt::AscendingOrder);
        });
        layout->addWidget(box);
    }
    QWidgetAction* action = new QWidgetAction(menu);
    action->setDefaultWidget(boxes);
    menu->addAction(action);
    menu->addSeparator();
    menu->addAction(tr("Status colors..."), this, [this]()
    {
        BugShareStatusColorsDialog dialog(this);
        if (dialog.exec() == QDialog::Accepted) mTable->viewport()->update();
    });
    mColumns->setMenu(menu);
}

void BugSharePage::showProjectButtons()
{
    clearLayout(mProjectListLayout);
    mProjectButtons.clear();
    for (const rsbugshare::BugShareProject& project : mProjects)
    {
        BugShareNavigationItem* item = new BugShareNavigationItem(QString::fromStdString(project.name), mProjectList);
        item->setProject(QString::fromStdString(project.name), QString::fromStdString(project.key));
        connect(item, &BugShareNavigationItem::clicked, this, [this, item]() { openProject(mProjectButtons.indexOf(item)); });
        mProjectButtons.append(item);
        mProjectListLayout->addWidget(item);
    }
    if (mProjects.isEmpty())
    {
        BugShareNavigationLabel* none = new BugShareNavigationLabel(BugShareNavigationLabel::Muted, tr("No projects yet"), mProjectList);
        none->setContentsMargins(10, 0, 10, 0);
        mProjectListLayout->addWidget(none);
    }
    showUnread();
}

// Shows the name of the open project and who can see it
void BugSharePage::showProjectHeader()
{
    const rsbugshare::BugShareProject& project = mProjects[mActiveProject];
    const QString name = QString::fromStdString(project.name);
    const QString key = QString::fromStdString(project.key);
    mProjectTile->setProject(name, key);
    mProjectName->setText(name);
    mProjectName->setToolTip(name.toHtmlEscaped());
    const QString state = project.groupId.isNull() ? tr("Not shared") : project.own ? tr("Shared") : tr("Subscribed");
    mProjectInfo->setText(key + QString::fromUtf8(" · ") + state);
}

UserNotify* BugSharePage::createUserNotify(QObject* parent)
{
    return new BugShareUserNotify(this, parent);
}

int BugSharePage::unreadCount() const
{
    int count = 0;
    for (const QSet<QString>& issues : mUnread) count += issues.size();
    return count;
}

// Shows the number of unread issues on the project and Issues rows and lets RetroShare show it on the BugShare button
void BugSharePage::showUnread()
{
    const auto setCount = [](BugShareNavigationItem* item, int count, const QString& toolTip = QString())
    {
        item->setCount(count);
        const QString unread = count > 0 ? tr("%1 new or changed issue(s)").arg(count) : QString();
        item->setToolTip(toolTip.isEmpty() || unread.isEmpty() ? toolTip + unread : toolTip + "\n" + unread);
        item->setAccessibleDescription(unread);
    };
    // The buttons are made again after a change of the projects
    for (int i = 0; i < qMin(mProjectButtons.size(), mProjects.size()); ++i)
    {
        setCount(mProjectButtons[i], mUnread.value(idText(mProjects[i].groupId)).size(), projectText(mProjects[i]));
    }
    // The other projects are not visible while a project is open
    const int inActive = mActiveProject < 0 ? 0 : mUnread.value(idText(mProjects[mActiveProject].groupId)).size();
    setCount(mBack, unreadCount() - inActive);
    setCount(mIssuesItem, inActive);
    mMarkAllRead->setVisible(inActive > 0);
    emit unreadChanged();
}

// An issue is read when it is open while the user works with BugShare
void BugSharePage::markOpenIssueRead()
{
    if (mActiveProject < 0 || mSelectedKey.isEmpty() || !isVisible() || !isActiveWindow()) return;
    markIssueRead(mPanel->originalIssue());
}

void BugSharePage::markIssueRead(const BugShareIssue& issue)
{
    const auto unread = mUnread.find(issue.projectId);
    if (issue.id.isEmpty() || unread == mUnread.end() || !unread->remove(issue.id)) return;
    mExchange->markRead(RsGxsGroupId(issue.projectId.toStdString()), RsGxsMessageId(issue.id.toStdString()));
    showUnread();
    refresh();
}

void BugSharePage::markAllRead()
{
    if (mActiveProject < 0) return;
    const RsGxsGroupId projectId = mProjects[mActiveProject].groupId;
    if (mUnread.remove(idText(projectId)) == 0) return;
    mExchange->markRead(projectId);
    removeNotices(idText(projectId));
    showUnread();
    refresh();
}

// Adds what others did since the last time to the bar at the bottom
void BugSharePage::collectNotices(const QList<BugShareIssue>& issues)
{
    QSet<QString> existing;
    QList<BugShareNoticeBar::Notice> added;
    bool edited = false;
    for (const BugShareIssue& issue : issues)
    {
        existing.insert(issue.id);
        const auto add = [this, &issue, &added](const BugShareActivity& activity)
        {
            if (mNoticed.contains(activity.id) || !firstOwnId({toId(activity.authorId)}).isNull()) return;
            mNoticed.insert(activity.id);
            added.append({issue.projectId, issue.id, issue.key, activity});
        };
        if (issue.isNew) add(BugShareActivity::creationOf(issue));
        for (const BugShareActivity& activity : issue.activities)
        {
            if (activity.unread) add(activity);
            else if (activity.editUnread)
            {
                BugShareActivity edit = activity;
                edit.id = activity.editId;
                edit.time = activity.edited;
                add(edit);
            }
            // The comment can have been edited since its notice was added
            for (BugShareNoticeBar::Notice& notice : mNotices)
            {
                if (!activity.isComment() || notice.activity.id != activity.id || notice.activity.comment == activity.comment) continue;
                notice.activity.comment = activity.comment;
                edited = true;
            }
        }
    }
    std::stable_sort(added.begin(), added.end(), [](const BugShareNoticeBar::Notice& a, const BugShareNoticeBar::Notice& b) { return a.activity.time > b.activity.time; });
    const auto gone = [&existing](const BugShareNoticeBar::Notice& notice) { return !existing.contains(notice.issueId); };
    const int previous = mNotices.size();
    mNotices.erase(std::remove_if(mNotices.begin(), mNotices.end(), gone), mNotices.end());
    if (added.isEmpty() && !edited && previous == mNotices.size()) return;
    mNotices = added + mNotices;
    mNoticeBar->setNotices(mNotices);
}

// Removes the notices of one issue, or of the whole project if there is no issue ID
void BugSharePage::removeNotices(const QString& projectId, const QString& issueId)
{
    const auto matches = [&](const BugShareNoticeBar::Notice& notice) { return notice.projectId == projectId && (issueId.isEmpty() || notice.issueId == issueId); };
    const auto end = std::remove_if(mNotices.begin(), mNotices.end(), matches);
    if (end == mNotices.end()) return;
    mNotices.erase(end, mNotices.end());
    mNoticeBar->setNotices(mNotices);
}

void BugSharePage::openNotice(const QString& projectId, const QString& issueId)
{
    if (!leaveIssue()) return;
    const int index = indexOfProject(projectId);
    if (index < 0) return;
    if (index != mActiveProject) openProject(index);
    BugShareIssue issue;
    if (!mStore.findId(issueId, issue)) return;
    openIssue(issue.key);
    removeNotices(projectId, issueId);
}

void BugSharePage::showEvent(QShowEvent* event)
{
    MainPage::showEvent(event);
    markOpenIssueRead();
    // The user can have made commits meanwhile
    mRepositories->update();
    showRepositories();
    // Later, because a message must not stop RetroShare from showing the page
    QTimer::singleShot(0, this, &BugSharePage::showFileProblems);
}

void BugSharePage::showFileProblems()
{
    const QStringList problems = BugShareFile::takeProblems();
    if (!problems.isEmpty()) QMessageBox::warning(this, tr("BugShare"), problems.join("\n\n"));
}

void BugSharePage::changeEvent(QEvent* event)
{
    MainPage::changeEvent(event);
    if (event->type() == QEvent::ActivationChange) markOpenIssueRead();
}

// Lists the projects that were received but not subscribed
void BugSharePage::showOtherProjects(const QList<rsbugshare::BugShareProject>& projects)
{
    clearLayout(mOtherProjectsLayout);
    QWidget* parent = mOtherProjectsLayout->parentWidget();
    if (projects.isEmpty())
    {
        BugShareNavigationLabel* none = new BugShareNavigationLabel(BugShareNavigationLabel::Muted, tr("No projects received"), parent);
        mOtherProjectsLayout->addWidget(none);
        none->show(); // The size hint below leaves out widgets that are not shown yet
    }
    for (const rsbugshare::BugShareProject& project : projects)
    {
        QWidget* row = new QWidget(parent);
        QHBoxLayout* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(10);
        BugShareProjectTile* tile = new BugShareProjectTile(20, row);
        tile->setProject(QString::fromStdString(project.name), QString::fromStdString(project.key));
        BugShareNavigationLabel* name = new BugShareNavigationLabel(BugShareNavigationLabel::Text, QString::fromStdString(project.name), row);
        const QString owner = BugShareIssue::identityName(project.ownerId.isNull() ? QString() : QString::fromStdString(project.ownerId.toStdString()));
        name->setToolTip("<p>" + projectText(project).toHtmlEscaped() + "</p><p>" + tr("Owner: %1").arg(owner.isEmpty() ? tr("Unknown") : owner).toHtmlEscaped()
            + "</p><p>" + QString::fromStdString(project.description).left(500).toHtmlEscaped() + "</p>");
        QToolButton* button = new QToolButton(row);
        button->setText(tr("Subscribe"));
        const RsGxsGroupId id = project.groupId;
        connect(button, &QToolButton::clicked, this, [this, button, id]()
        {
            button->setEnabled(false);
            const QPointer<QToolButton> clicked(button);
            mExchange->subscribe(id, true, [this, clicked](bool success)
            {
                if (success) return;
                if (clicked) clicked->setEnabled(true);
                QMessageBox::warning(this, tr("BugShare"), tr("Could not subscribe to the project."));
            });
        });
        rowLayout->addWidget(tile);
        rowLayout->addWidget(name, 1);
        rowLayout->addWidget(button);
        mOtherProjectsLayout->addWidget(row);
        row->show();
    }
    // The list is as high as its projects and scrolls only if there is no more room
    mOtherProjectsArea->setMaximumHeight(mOtherProjectsLayout->sizeHint().height());
}

void BugSharePage::unsubscribeProject()
{
    if (mActiveProject < 0 || !leaveIssue()) return;
    const rsbugshare::BugShareProject project = mProjects[mActiveProject];
    if (QMessageBox::question(this, tr("Unsubscribe"), tr("Stop receiving the issues of %1?").arg(QString::fromStdString(project.name))) != QMessageBox::Yes) return;
    mExchange->subscribe(project.groupId, false, [this](bool success)
    {
        if (!success) QMessageBox::warning(this, tr("BugShare"), tr("Could not unsubscribe from the project."));
    });
}

int BugSharePage::indexOfProject(const QString& projectId) const
{
    for (int i = 0; i < mProjects.size(); ++i)
    {
        if (!projectId.isEmpty() && idText(mProjects[i].groupId) == projectId) return i;
    }
    return -1;
}

// Makes the store, the label colors and the buttons belong to the open project
void BugSharePage::selectActiveProject()
{
    const rsbugshare::BugShareProject& project = mProjects[mActiveProject];
    const bool others = !project.groupId.isNull() && !project.own;
    mStore.setProject(idText(project.groupId), activeProjectKey());
    BugShareLabels::instance()->setProjectColors(toColors(project.labelColors));
    mEditProject->setVisible(!others);
    mSubscription->setVisible(others);
    showCodeButton();
    showProjectHeader();
}

// Shows what GXS has now
void BugSharePage::showLoaded(const QList<rsbugshare::BugShareProject>& loaded, const QList<BugShareIssue>& loadedIssues)
{
    QList<BugShareIssue> issues; // Without the hidden ones
    for (const BugShareIssue& issue : loadedIssues)
    {
        if (!issue.hidden) issues.append(issue);
    }
    QList<rsbugshare::BugShareProject> joined;
    QList<rsbugshare::BugShareProject> others;
    for (const rsbugshare::BugShareProject& project : loaded)
    {
        (project.own || project.subscribed ? joined : others).append(project);
    }

    const QString activeKey = activeProjectKey();
    QString activeId = mActiveProject < 0 ? QString() : idText(mProjects[mActiveProject].groupId);
    QList<rsbugshare::BugShareProject> projects;
    bool adopted = false;
    for (int index = 0; index < mProjects.size(); ++index)
    {
        const rsbugshare::BugShareProject& project = mProjects[index];
        int found = -1;
        for (int i = 0; i < joined.size() && found < 0; ++i)
        {
            const rsbugshare::BugShareProject& candidate = joined[i];
            // RetroShare can have been closed after an own project was published and before its ID was saved
            const bool unsavedId = project.groupId.isNull() && candidate.own && candidate.key == project.key && indexOfProject(idText(candidate.groupId)) < 0;
            if (unsavedId && mStore.shareProject(QString::fromStdString(project.key), idText(candidate.groupId)))
            {
                adopted = true;
                if (index == mActiveProject) activeId = idText(candidate.groupId);
                found = i;
            }
            else if (candidate.groupId == project.groupId) found = i;
        }
        if (found >= 0) projects.append(joined.takeAt(found));
        else if (project.groupId.isNull() || project.own) projects.append(project);
    }
    projects.append(joined);
    mProjects = projects;
    if (adopted) saveProjects();
    QHash<QString, int> lastNumbers;
    for (const rsbugshare::BugShareProject& project : loaded) lastNumbers.insert(idText(project.groupId), project.lastNumber);
    mStore.setPublishedIssues(loadedIssues, lastNumbers);
    mUnread.clear();
    for (const BugShareIssue& issue : issues)
    {
        if (issue.unread) mUnread[issue.projectId].insert(issue.id);
    }

    if (mActiveProject >= 0)
    {
        int active = indexOfProject(activeId);
        for (int i = 0; i < mProjects.size() && activeId.isEmpty(); ++i)
        {
            if (mProjects[i].groupId.isNull() && QString::fromStdString(mProjects[i].key) == activeKey)
            {
                active = i;
                break;
            }
        }
        mActiveProject = active;
        if (active < 0)
        {
            closeIssue();
            closeProject();
        }
        else
        {
            selectActiveProject();
            if (!mSelectedKey.isEmpty())
            {
                // The key can change if somebody else used it first
                BugShareIssue issue;
                const bool hiddenOpen = isHiddenIssueOpen();
                if (mStore.findId(mPanel->originalIssue().id, issue) || (hiddenOpen && mStore.findHiddenId(mPanel->originalIssue().id, issue))) mSelectedKey = issue.key;
                const bool exists = mStore.find(mSelectedKey, issue);
                if (exists && !mPanel->isModified()) openIssue(mSelectedKey);
                else if (exists) mActivity->setIssue(issue, RsGxsId());
                else if (hiddenOpen) openIssue(mSelectedKey); // Closes it if it does not exist
                else
                {
                    if (mPanel->isModified())
                    {
                        const BugShareIssue edited = mPanel->issue();
                        QTimer::singleShot(0, this, [this, edited]() { keepDeletedIssue(edited); });
                    }
                    closeIssue();
                }
            }
            refresh();
        }
    }
    collectNotices(issues);
    updateWindows(true);
    showProjectButtons();
    showOtherProjects(others);
    // An open issue with unsaved edits does not show the change yet
    if (!mPanel->isModified()) markOpenIssueRead();

    if (!mLoadedOnce)
    {
        // Issues that could not be published before RetroShare was closed
        mLoadedOnce = true;
        publishIssues();
    }
}

bool BugSharePage::addLabelColors(rsbugshare::BugShareProject& project) const
{
    bool changed = false;
    const QHash<QString, QColor> colors = BugShareLabels::instance()->chosenColors();
    for (const BugShareIssue& issue : mStore.all(idText(project.groupId), QString::fromStdString(project.key)))
    {
        for (const QString& label : BugShareLabels::split(issue.labels))
        {
            const auto color = colors.constFind(label.toLower());
            if (color == colors.constEnd()) continue;
            std::string& shared = project.labelColors[label.toLower().toStdString()];
            const std::string chosen = color.value().name().toStdString();
            changed = changed || shared != chosen;
            shared = chosen;
        }
    }
    return changed;
}

// Publishes a project, or its changes if it is already shared
void BugSharePage::shareProject(int index)
{
    if (index < 0 || index >= mProjects.size()) return;
    rsbugshare::BugShareProject& project = mProjects[index];
    const QString key = QString::fromStdString(project.key);
    addLabelColors(project);
    if (mPublishingProjects.contains(key))
    {
        mChangedProjects.insert(key); // Published again as soon as the running one is done
        return;
    }

    const bool isNew = project.groupId.isNull();
    mPublishingProjects.insert(key);
    mExchange->publishProject(project, [this, key, isNew](const QString& projectId)
    {
        mPublishingProjects.remove(key);
        const bool changed = mChangedProjects.remove(key);
        if (mActiveProject >= 0 && mView == ViewCode) refresh(); // Another repository can be chosen again
        // The next one also has the changes of this one, so it does not matter if this one failed
        const auto shareAgain = [this, key]()
        {
            for (int i = 0; i < mProjects.size(); ++i)
            {
                if (!mProjects[i].own || QString::fromStdString(mProjects[i].key) != key) continue;
                shareProject(i);
                return;
            }
        };
        if (changed && !isNew)
        {
            shareAgain();
            return;
        }
        if (projectId.isEmpty())
        {
            QMessageBox::warning(this, tr("Share project"), isNew ? tr("%1 could not be shared and is only on this computer. Edit the project to try again.").arg(key) : tr("The changes of %1 could not be shared.").arg(key));
            if (!isNew) return;
            for (rsbugshare::BugShareProject& candidate : mProjects)
            {
                if (candidate.groupId.isNull() && QString::fromStdString(candidate.key) == key) candidate.shared = false;
            }
            saveProjects();
            return;
        }
        if (!isNew) return;
        for (int i = 0; i < mProjects.size(); ++i)
        {
            rsbugshare::BugShareProject& candidate = mProjects[i];
            if (!candidate.groupId.isNull() || QString::fromStdString(candidate.key) != key) continue;
            candidate.groupId = RsGxsGroupId(projectId.toStdString());
            candidate.own = candidate.subscribed = candidate.shared = true;
            QString error;
            if (!saveProjects(&error) || !mStore.shareProject(key, projectId, &error)) QMessageBox::warning(this, tr("Share project"), error);
            if (i == mActiveProject) selectActiveProject();
            break;
        }
        if (changed) shareAgain();
        publishIssues();
    });
}

void BugSharePage::shareLabelColors()
{
    shareNewLabelColors(mActiveProject);
}

// A color can be chosen before the issue with its label is saved, so this is also called after saving
void BugSharePage::shareNewLabelColors(int index)
{
    if (index < 0 || !mProjects[index].own || mProjects[index].groupId.isNull()) return;
    if (addLabelColors(mProjects[index])) shareProject(index);
}

RsGxsId BugSharePage::reporterFor(const BugShareIssue& issue) const
{
    const int project = indexOfProject(issue.projectId);
    if (project < 0) return RsGxsId();
    return firstOwnId({toId(issue.reporterId), mProjects[project].ownerId});
}

// Identity of the user that may change the issue, or a null ID. See BugShareSharing::issues().
RsGxsId BugSharePage::editorFor(const BugShareIssue& issue, bool deletes) const
{
    const int project = indexOfProject(issue.projectId);
    if (project < 0) return RsGxsId();
    return firstOwnId({mProjects[project].ownerId, toId(issue.reporterId), deletes ? RsGxsId() : toId(issue.assigneeId)});
}

int BugSharePage::projectOf(const BugShareIssue& issue) const
{
    if (!issue.projectId.isEmpty()) return indexOfProject(issue.projectId);
    for (int i = 0; i < mProjects.size(); ++i)
    {
        if (mProjects[i].groupId.isNull() && QString::fromStdString(mProjects[i].key) == issue.projectKey) return i;
    }
    return -1;
}

// Finds the current version of an issue that is shown somewhere
bool BugSharePage::findCurrent(const BugShareIssue& version, BugShareIssue& issue) const
{
    if (mStore.findCurrent(version, issue)) return true;
    if (!version.projectId.isEmpty()) return false;
    // The project can have been shared since the issue was opened
    for (const rsbugshare::BugShareProject& project : mProjects)
    {
        BugShareIssue shared = version;
        shared.projectId = idText(project.groupId);
        if (project.own && QString::fromStdString(project.key) == version.projectKey && mStore.findCurrent(shared, issue)) return true;
    }
    return false;
}

// Identity of the user that belongs to the project or the issue, or a null ID
RsGxsId BugSharePage::authorFor(const BugShareIssue& issue) const
{
    const int project = projectOf(issue);
    if (project < 0) return RsGxsId();
    const RsGxsId author = firstOwnId({mProjects[project].ownerId, toId(issue.reporterId), toId(issue.assigneeId)});
    const std::set<RsGxsId> allowed = circleMembers(mProjects[project]);
    return author.isNull() ? firstOwnId(QList<RsGxsId>(allowed.begin(), allowed.end())) : author;
}

// Publishes the new issues of shared projects one after the other, because an issue needs the ID of its epic.
// An issue that can not be published does not stop the others, except for those of an epic.
void BugSharePage::publishIssues()
{
    if (mPublishingIssue) return;
    for (const BugShareIssue& issue : mStore.unpublishedIssues())
    {
        const QString name = issueName(issue);
        if (BugShareSharing::remainingBytes(issue) < 0)
        {
            // changeIssue() publishes it when the user has shortened it
            if (!mSkippedIssues.contains(name)) mPublishProblems.append(tr("%1 is too large for a message of RetroShare. Shorten its description by %2 bytes to share it.").arg(issue.key).arg(-BugShareSharing::remainingBytes(issue)));
            mSkippedIssues.insert(name);
            continue;
        }
        if (mSkippedIssues.contains(name)) continue;
        BugShareIssue epic = issue;
        epic.key = issue.epicKey;
        if (!issue.epicKey.isEmpty() && mSkippedIssues.contains(issueName(epic))) continue;
        rsbugshare::BugShareBug bug;
        bug.authorId = reporterFor(issue);
        if (bug.authorId.isNull()) continue;
        bug.projectId = RsGxsGroupId(issue.projectId.toStdString());
        bug.fields = BugShareSharing::newFields(issue, mStore.publishedId(issue.projectId, issue.epicKey));
        mPublishingIssue = true;
        mExchange->publishBug(bug, [this, issue, name](const QString& id)
        {
            mPublishingIssue = false;
            if (id.isEmpty())
            {
                mSkippedIssues.insert(name);
                mPublishProblems.append(tr("%1 could not be shared yet. BugShare tries again after the next start.").arg(issue.key));
                publishIssues();
                return;
            }
            BugShareIssue sent = issue;
            sent.id = id;
            BugShareIssue current;
            // The user can have edited or deleted the issue meanwhile
            if (mStore.setPublished(issue, id, current)) publishChange(sent, current);
            else publishFields(sent, reporterFor(sent), BugShareSharing::hiddenFields(sent, true));
            // Comments that were written before the issue was published. The new message does not have them.
            for (const BugShareActivity& activity : current.activities)
            {
                if (activity.isComment()) publishComment(sent, activity);
            }
            if (mSelectedKey == issue.key && !mPanel->isModified()) openIssue(mSelectedKey);
            updateWindows();
            publishIssues();
        });
        return;
    }
    // Later, because a message must not stop what the page is doing now
    if (!mPublishProblems.isEmpty()) QTimer::singleShot(0, this, &BugSharePage::showPublishProblems);
}

void BugSharePage::showPublishProblems()
{
    const QStringList problems = mPublishProblems;
    mPublishProblems.clear();
    if (!problems.isEmpty()) QMessageBox::warning(this, tr("BugShare"), problems.join("\n\n"));
}

void BugSharePage::publishChange(const BugShareIssue& before, const BugShareIssue& after)
{
    const std::map<std::string, std::string> fields = BugShareSharing::changedFields(before, after, mStore.publishedId(after.projectId, after.epicKey));
    // The rights before the change count
    if (!fields.empty()) publishFields(before, editorFor(before), fields);
}

void BugSharePage::publishFields(const BugShareIssue& issue, const RsGxsId& author, const std::map<std::string, std::string>& fields)
{
    rsbugshare::BugShareBug bug;
    bug.projectId = RsGxsGroupId(issue.projectId.toStdString());
    bug.bugId = RsGxsMessageId(issue.id.toStdString());
    bug.authorId = author;
    bug.fields = fields;
    const QString key = issue.key;
    mExchange->publishBug(bug, [this, key](const QString& id)
    {
        if (id.isEmpty()) QMessageBox::warning(this, tr("BugShare"), tr("The change of %1 could not be shared.").arg(key));
    });
}

void BugSharePage::publishComment(const BugShareIssue& issue, const BugShareActivity& comment, BugShareActivityView* view)
{
    rsbugshare::BugShareBug bug;
    bug.projectId = RsGxsGroupId(issue.projectId.toStdString());
    bug.bugId = RsGxsMessageId(issue.id.toStdString());
    bug.authorId = toId(comment.authorId);
    bug.fields = BugShareSharing::commentFields(comment);
    const QPointer<BugShareActivityView> writtenIn(view);
    mExchange->publishBug(bug, [this, issue, comment, writtenIn](const QString& id)
    {
        if (!id.isEmpty()) return;
        // Give the text back if the issue is still open
        if (writtenIn && writtenIn->issueId() == issue.id && writtenIn->comment().isEmpty()) writtenIn->setComment(comment.comment);
        QMessageBox::warning(this, tr("BugShare"), tr("The comment on %1 could not be shared.").arg(issue.key));
    });
}

void BugSharePage::publishEditedComment(const BugShareIssue& issue, const BugShareActivity& previous, const BugShareActivity& comment, BugShareActivityView* view)
{
    rsbugshare::BugShareBug bug;
    bug.projectId = RsGxsGroupId(issue.projectId.toStdString());
    bug.bugId = RsGxsMessageId(issue.id.toStdString());
    bug.authorId = toId(comment.authorId);
    bug.fields = BugShareSharing::editedCommentFields(comment);
    const QPointer<BugShareActivityView> writtenIn(view);
    mExchange->publishBug(bug, [this, issue, previous, comment, writtenIn](const QString& id)
    {
        if (!id.isEmpty()) return;
        // Give the text back if the issue is still open
        if (writtenIn && writtenIn->issueId() == issue.id && !writtenIn->isEditing())
        {
            writtenIn->startEditing(previous);
            writtenIn->setComment(comment.comment);
        }
        QMessageBox::warning(this, tr("BugShare"), tr("The edited comment on %1 could not be shared.").arg(issue.key));
    });
}

// Everybody who receives the project can comment, also without the right to change the issue
void BugSharePage::addComment(BugShareActivityView* view, const BugShareIssue& version)
{
    BugShareIssue issue;
    if (view->comment().isEmpty() || !findCurrent(version, issue)) return;
    const int project = projectOf(issue);
    if (project < 0) return;
    const bool editing = view->isEditing();
    const BugShareActivity previous = view->editedComment();
    const QString title = editing ? tr("Edit comment") : tr("Add comment");
    const RsGxsId author = editing ? toId(previous.authorId) : view->author();
    const std::set<RsGxsId> allowed = circleMembers(mProjects[project]);
    if (view->comment().size() > MAX_COMMENT_LENGTH)
    {
        QMessageBox::warning(view, title, tr("The comment is too long. It can have up to %1 characters.").arg(MAX_COMMENT_LENGTH));
        return;
    }
    if (author.isNull())
    {
        QMessageBox::warning(view, title, tr("Choose an identity for the comment. If the list is empty, create an identity in RetroShare first."));
        return;
    }
    if (!allowed.empty() && !allowed.count(author))
    {
        QMessageBox::warning(view, title, tr("This identity is not a member of the circle of this project, so nobody would receive the comment. Choose another identity."));
        return;
    }
    BugShareActivity comment = newActivity(author, view->comment());
    if (editing)
    {
        // The issue can have been published since the editing started, and the comment has an ID only then
        const auto isPrevious = [&previous](const BugShareActivity& activity)
        {
            if (!previous.id.isEmpty()) return activity.id == previous.id;
            return activity.authorId == previous.authorId && activity.time == previous.time && activity.comment == previous.comment;
        };
        const auto it = std::find_if(issue.activities.begin(), issue.activities.end(), isPrevious);
        if (it == issue.activities.end() || firstOwnId({author}).isNull() || (!issue.id.isEmpty() && it->id.isEmpty()))
        {
            QMessageBox::warning(view, title, tr("This comment cannot be changed at the moment. Try again later."));
            return;
        }
        it->edited = comment.time;
        it->comment = comment.comment;
        ++it->edits;
        comment = *it;
    }
    else issue.activities.append(comment);
    QString error;
    if (!mStore.update(issue, &error))
    {
        QMessageBox::warning(view, tr("BugShare"), error);
        return;
    }
    if (editing) view->stopEditing(); else view->setComment(QString());
    view->setIssue(issue, RsGxsId());
    if (!issue.id.isEmpty() && editing) publishEditedComment(issue, previous, comment, view);
    else if (!issue.id.isEmpty()) publishComment(issue, comment, view);
    showChange();
}

void BugSharePage::createProject()
{
    if (!leaveIssue()) return;
    BugShareProjectDialog dialog(this);
    while (dialog.exec() == QDialog::Accepted)
    {
        const rsbugshare::BugShareProject project = dialog.project();
        bool keyUsed = false;
        for (const rsbugshare::BugShareProject& other : mProjects) keyUsed = keyUsed || ((other.own || other.groupId.isNull()) && other.key == project.key);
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
        showProjectButtons();
        openProject(mProjects.size() - 1);
        if (project.shared) shareProject(mActiveProject);
        return;
    }
}

void BugSharePage::editProject()
{
    if (mActiveProject < 0) return;
    BugShareProjectDialog dialog(this);
    const rsbugshare::BugShareProject shown = mProjects[mActiveProject];
    dialog.setProject(shown);
    if (dialog.exec() != QDialog::Accepted || mActiveProject < 0) return;
    // Read after the dialog, because the project can be updated while it is open
    const rsbugshare::BugShareProject previous = mProjects[mActiveProject];
    const rsbugshare::BugShareProject edited = dialog.project();
    rsbugshare::BugShareProject project = previous;
    project.name = edited.name;
    project.description = edited.description;
    if (project.groupId.isNull())
    {
        project.ownerId = edited.ownerId;
        project.shared = edited.shared;
        setDistribution(project, edited);
        if (project.shared && QMessageBox::question(this, tr("Share project"),
            tr("Share %1 with all its issues? %2 This can not be undone.").arg(QString::fromStdString(project.name), receiversText(project))) != QMessageBox::Yes)
        {
            project.shared = false;
        }
    }
    else
    {
        const QString name = QString::fromStdString(project.name);
        const bool newOwner = edited.ownerId != shown.ownerId;
        const bool newDistribution = !edited.hasSameDistribution(shown);
        QStringList text;
        if (newOwner)
        {
            text << tr("Change the owner of %1 to %2? Others can see that both identities belong to you.").arg(name, BugShareIssue::identityName(QString::fromStdString(edited.ownerId.toStdString())));
        }
        if (newDistribution)
        {
            QString receivers = tr("Change who can receive %1?").arg(name) + " " + receiversText(edited);
            if (edited.distribution == RsGxsCircleType::EXTERNAL) receivers += " " + tr("Issues and comments of people outside of the circle are not sent any more.");
            text << receivers;
            if (edited.distribution != RsGxsCircleType::PUBLIC) text << tr("Everybody keeps what they have received already.");
        }
        if (!text.isEmpty() && QMessageBox::question(this, tr("Edit project"), text.join("\n\n")) == QMessageBox::Yes)
        {
            if (newOwner) setOwner(project, edited.ownerId);
            if (newDistribution) setDistribution(project, edited);
        }
    }
    if (mActiveProject < 0) return;
    // It can have been published while the question above was open
    const rsbugshare::BugShareProject& current = mProjects[mActiveProject];
    if (project.groupId.isNull() && !current.groupId.isNull())
    {
        project.groupId = current.groupId;
        project.own = project.subscribed = project.shared = true;
    }
    mProjects[mActiveProject] = project;
    QString error;
    if (!saveProjects(&error))
    {
        mProjects[mActiveProject] = previous;
        QMessageBox::warning(this, tr("Edit project"), error);
        return;
    }
    showProjectHeader();
    showProjectButtons();
    if (project.shared) shareProject(mActiveProject);
}

void BugSharePage::openProject(int index)
{
    if (index < 0 || index >= mProjects.size()) return;
    closeIssue();
    mActiveProject = index;
    selectActiveProject();
    mProjectList->hide();
    mProjectNavigation->show();
    mEmptyView->hide();
    mEmptyView->parentWidget()->setBackgroundRole(QPalette::NoRole);
    mEmptyView->parentWidget()->setAutoFillBackground(false);
    mProjectView->show();
    {
        const QSignalBlocker blocker(mFilter);
        mFilter->clear();
    }
    mTimeline->showToday();
    showView(ViewIssues);
    showUnread();
}

void BugSharePage::closeProject()
{
    if (!leaveIssue()) return;
    closeIssue();
    mActiveProject = -1;
    mProjectNavigation->hide();
    mProjectList->show();
    mProjectView->hide();
    mEmptyView->show();
    // Also behind the notices below the welcome page
    mEmptyView->parentWidget()->setBackgroundRole(QPalette::Base);
    mEmptyView->parentWidget()->setAutoFillBackground(true);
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
    case ViewCode:
        closeIssue(); // Only the other pages have an open issue beside them
        mViewTitle->setText(tr("Code"));
        mViews->setCurrentWidget(mCode);
        break;
    }
    mFilter->setPlaceholderText(view == ViewCode ? tr("Search commits") : tr("Search issues"));
    mColumns->setVisible(view == ViewIssues);
    if (view != ViewIssues && isHiddenIssueOpen()) closeIssue(); // Only the list shows hidden issues
    refresh();
}

void BugSharePage::refresh()
{
    const QString filter = mFilter->text().trimmed();
    QStringList projectLabels;
    QList<BugShareIssue> projectIssues;
    QList<BugShareIssue> issues;
    QStringList found;
    const QSet<QString> unread = mUnread.value(mActiveProject < 0 ? QString() : idText(mProjects[mActiveProject].groupId));
    for (BugShareIssue issue : mStore.all())
    {
        issue.unread = unread.contains(issue.id);
        projectIssues.append(issue);
        for (const QString& label : BugShareLabels::split(issue.labels))
        {
            if (!projectLabels.contains(label, Qt::CaseInsensitive)) projectLabels.append(label);
        }
        if (!filter.isEmpty() && !matches(issue, filter)) continue;
        issues.append(issue);
        found.append(issue.key);
    }
    BugShareLabels::instance()->setKnownLabels(projectLabels);
    for (const BugShareIssue& issue : mStore.hiddenIssues())
    {
        if (mView == ViewIssues && mShowHidden && (filter.isEmpty() || matches(issue, filter))) issues.append(issue);
    }
    switch (mView)
    {
    case ViewTimeline: mTimeline->setIssues(projectIssues, found); break;
    case ViewBoard: mBoard->setIssues(issues); break;
    case ViewIssues: fillTable(issues); break;
    case ViewCode: showCode(filter); break;
    }
    selectRow(mSelectedKey);
}

void BugSharePage::showCode(const QString& filter)
{
    if (mActiveProject < 0) return;
    const rsbugshare::BugShareProject& project = mProjects[mActiveProject];
    const QString repositoryId = mRepositories->repositoryOf(project);
    QHash<QString, QString> summaries;
    for (const BugShareIssue& issue : mStore.all()) summaries.insert(issue.key, issue.summary);
    mCode->setRepositories(*mRepositories, project, mPublishingProjects.contains(activeProjectKey()));
    mCode->setCommits(repositoryId, activeProjectKey(), mRepositories->commits(repositoryId, activeProjectKey()), summaries, filter);
}

// The choice of the owner is part of the project, everybody else chooses only for themselves
void BugSharePage::chooseRepository(const QString& choice)
{
    if (mActiveProject < 0) return;
    rsbugshare::BugShareProject& project = mProjects[mActiveProject];
    if (!BugShareRepositories::isOwner(project))
    {
        mRepositories->setLocalChoice(project, choice);
        return;
    }
    const rsbugshare::BugShareProject previous = project;
    project.repositoryId = choice.toStdString();
    project.repositoryName = mRepositories->nameOf(choice).toStdString();
    QString error;
    if (!saveProjects(&error))
    {
        project = previous;
        QMessageBox::warning(this, tr("BugShare"), error);
        refresh();
        return;
    }
    if (project.shared && (project.repositoryId != previous.repositoryId || project.repositoryName != previous.repositoryName)) shareProject(mActiveProject);
    mRepositories->removeLocalChoice(project); // Shows the choice
}

// Without RetroGit the Code page only says that the project has a repository
void BugSharePage::showCodeButton()
{
    const bool visible = mRepositories->isAvailable() || (mActiveProject >= 0 && BugShareRepositories::hasSharedRepository(mProjects[mActiveProject]));
    mDevelopment->setVisible(visible);
    if (!visible && mActiveProject >= 0 && mView == ViewCode) showView(ViewIssues);
}

// Shows what RetroGit has now, wherever it is visible
void BugSharePage::showRepositories()
{
    showCodeButton();
    if (mActiveProject >= 0 && mView == ViewCode) refresh();
    if (mActiveProject >= 0 && !mSelectedKey.isEmpty()) showCommitsOf(mPanel->originalIssue(), mActivity);
    for (const QPointer<BugShareIssueWindow>& window : mWindows)
    {
        if (window) showCommitsOf(window->panel()->originalIssue(), window->activityView());
    }
}

void BugSharePage::showCommitsOf(const BugShareIssue& issue, BugShareActivityView* view)
{
    QList<BugShareRepositories::Commit> commits;
    const int project = projectOf(issue);
    if (project >= 0 && mRepositories->isAvailable())
    {
        QStringList keys;
        for (const BugShareIssue& other : mStore.all(issue.projectId, issue.projectKey)) keys.append(other.key);
        for (const BugShareRepositories::Commit& commit : mRepositories->commits(mRepositories->repositoryOf(mProjects[project]), QString::fromStdString(mProjects[project].key)).list)
        {
            const auto isThis = [&](const QString& written) { return BugShareRepositories::knownKey(written, keys) == issue.key; };
            if (std::any_of(commit.issues.begin(), commit.issues.end(), isThis)) commits.append(commit);
        }
    }
    view->setCommits(commits);
}

void BugSharePage::openCommit(const BugShareIssue& issue, const QString& hash)
{
    const int project = projectOf(issue);
    if (project >= 0) mRepositories->open(mRepositories->repositoryOf(mProjects[project]), hash);
}

QVariantList BugSharePage::issuesIn(const QString& repositoryId, const QString& text) const
{
    QVariantList result;
    if (!mRepositories->isAvailable()) return result;
    for (const rsbugshare::BugShareProject& project : mProjects)
    {
        const QString projectKey = QString::fromStdString(project.key);
        const QStringList written = BugShareRepositories::keysIn(text, projectKey);
        if (written.isEmpty() || repositoryId.isEmpty() || mRepositories->repositoryOf(project) != repositoryId) continue;
        QHash<QString, BugShareIssue> issues;
        for (const BugShareIssue& issue : mStore.all(idText(project.groupId), projectKey)) issues.insert(issue.key, issue);
        QStringList keys;
        for (const QString& key : written) keys.append(BugShareRepositories::knownKey(key, issues.keys()));
        keys.removeAll(QString());
        keys.removeDuplicates();
        for (const QString& key : keys)
        {
            QVariantMap issue;
            issue["key"] = key;
            issue["summary"] = issues[key].summary;
            issue["status"] = BugShareIssue::displayName(issues[key].status);
            result.append(issue);
        }
    }
    return result;
}

bool BugSharePage::openIssueOf(const QString& repositoryId, const QString& key)
{
    for (const rsbugshare::BugShareProject& project : mProjects)
    {
        if (repositoryId.isEmpty() || mRepositories->repositoryOf(project) != repositoryId) continue;
        for (const BugShareIssue& issue : mStore.all(idText(project.groupId), QString::fromStdString(project.key)))
        {
            if (issue.key != key) continue;
            // Later, because leaving a modified bug opens a message box, and the other plugin is still in its own event
            QTimer::singleShot(0, this, [this, issue]()
            {
                MainWindow::showWindow(this);
                const int index = projectOf(issue);
                if (index < 0 || (index == mActiveProject && issue.key == mSelectedKey) || !leaveIssue()) return;
                if (index != mActiveProject) openProject(index);
                openIssue(issue.key);
            });
            return true;
        }
    }
    return false;
}

void BugSharePage::fillTable(const QList<BugShareIssue>& issues)
{
    const QSignalBlocker blocker(mTable);
    const int position = mTable->verticalScrollBar()->value();
    mTable->setRowCount(0);

    const QHeaderView* header = mTable->horizontalHeader();
    for (const BugShareIssue& issue : sorted(issues, header->sortIndicatorSection(), header->sortIndicatorOrder()))
    {
        const int row = mTable->rowCount();
        mTable->insertRow(row);
        const QStringList values = {BugShareIssue::displayName(issue.type), issue.key, issue.summary, BugShareIssue::displayName(issue.priority), BugShareIssue::displayName(issue.status), issue.assigneeName(), issue.reporterName(), issue.labels, dayText(issue.created), dayText(issue.updated), dateText(issue.dueDate)};
        for (int column = 0; column < values.size(); ++column)
        {
            QTableWidgetItem* item = new QTableWidgetItem(values[column]);
            item->setData(Qt::UserRole, issue.key);
            QFont font = mTable->font();
            font.setBold(issue.unread);
            item->setFont(font);
            mTable->setItem(row, column, item);
        }
        for (int column = 0; column < values.size() && issue.hidden; ++column)
        {
            QTableWidgetItem* item = mTable->item(row, column);
            item->setData(BugShareIndicators::ROLE_HIDDEN, true);
            item->setForeground(BugShareColors::mix(mTable->palette(), 45));
            item->setToolTip(tr("Hidden for everyone"));
        }
        mTable->item(row, ColumnType)->setIcon(QIcon(BugShareIssue::typeIconPath(issue.type)));
        mTable->item(row, ColumnStatus)->setData(BugShareStatusDelegate::ROLE_VALUE, issue.status);
        mTable->item(row, ColumnPriority)->setData(BugSharePriorityDelegate::ROLE_VALUE, issue.priority);
        mTable->item(row, ColumnPriority)->setToolTip(values[ColumnPriority]);
        const auto showIdentity = [this, row, &values](int column, const QString& id)
        {
            if (values[column].isEmpty()) return;
            QTableWidgetItem* item = mTable->item(row, column);
            item->setData(ROLE_IDENTITY_ID, id);
            item->setIcon(BugShareAvatars::instance()->icon(id));
        };
        showIdentity(ColumnAssignee, issue.assigneeId);
        showIdentity(ColumnReporter, issue.reporterId);
    }
    mTable->doItemsLayout();
    mTable->verticalScrollBar()->setValue(position);
}

// Shows the avatar and nickname of an identity that was not loaded yet when the list was filled
void BugSharePage::updateIdentity(const QString& id)
{
    mBoard->updateAssignee(id);
    if (mView != ViewIssues) return;
    for (int row = 0; row < mTable->rowCount(); ++row)
    {
        for (const int column : {ColumnAssignee, ColumnReporter})
        {
            QTableWidgetItem* item = mTable->item(row, column);
            if (item->data(ROLE_IDENTITY_ID).toString() != id) continue;
            item->setText(BugShareIssue::identityName(id, item->text()));
            item->setIcon(BugShareAvatars::instance()->icon(id));
        }
    }
    const int sortColumn = mTable->horizontalHeader()->sortIndicatorSection();
    if (sortColumn == ColumnAssignee || sortColumn == ColumnReporter) refresh();
}

void BugSharePage::newIssue()
{
    if (mActiveProject < 0 || !leaveIssue()) return;
    BugShareIssueDialog dialog(activeProjectKey(), activeEpics(), circleMembers(mProjects[mActiveProject]), this);
    createIssue(dialog);
}

// Somebody else hid the issue for everyone while the user was editing it
void BugSharePage::keepDeletedIssue(const BugShareIssue& edited)
{
    if (indexOfProject(edited.projectId) < 0) return;
    if (QMessageBox::question(this, tr("Issue hidden"), tr("%1 was hidden for everyone while you were editing it. Create a new issue with your text?").arg(edited.key)) != QMessageBox::Yes) return;
    // It can be edited in a window while another project is open
    const int project = indexOfProject(edited.projectId);
    if (project < 0 || (project != mActiveProject && !leaveIssue())) return;
    if (project != mActiveProject) openProject(project);
    BugShareIssueDialog dialog(activeProjectKey(), activeEpics(), circleMembers(mProjects[mActiveProject]), this);
    dialog.setIssue(edited);
    createIssue(dialog);
}

void BugSharePage::createIssue(BugShareIssueDialog& dialog)
{
    while (dialog.exec() == QDialog::Accepted && mActiveProject >= 0)
    {
        QString error;
        if (mStore.add(dialog.issue(), &error))
        {
            refresh();
            // The open issue can now be added to a new epic
            if (!mSelectedKey.isEmpty()) openIssue(mSelectedKey);
            updateWindows();
            publishIssues();
            shareNewLabelColors(mActiveProject);
            return;
        }
        QMessageBox::warning(this, tr("BugShare"), error);
    }
}

bool BugSharePage::saveIssue()
{
    if (mSelectedKey.isEmpty() || !changeIssue(mPanel->originalIssue(), mPanel->issue(), this)) return false;
    if (!mSelectedKey.isEmpty()) openIssue(mSelectedKey);
    return true;
}

// A shared issue is only hidden, because its messages cannot be deleted from the network
void BugSharePage::deleteIssue(const BugShareIssue& version, QWidget* parent)
{
    BugShareIssue issue;
    const bool shared = findCurrent(version, issue) ? !issue.id.isEmpty() : !version.id.isEmpty();
    const QString title = shared ? tr("Hide issue") : tr("Delete issue");
    const QString question = shared
        ? tr("Hide %1 for everyone? Its messages stay in the RetroShare network. The project owner and the reporter can unhide it later, with \"Show hidden issues\" in the settings.").arg(version.key)
        : tr("Delete %1 permanently?").arg(version.key);
    if (QMessageBox::question(parent, title, question) != QMessageBox::Yes) return;
    if (!findCurrent(version, issue))
    {
        QMessageBox::warning(parent, tr("BugShare"), version.id.isEmpty() ? tr("The selected issue no longer exists.") : tr("The selected issue was hidden."));
        return;
    }
    if (!shared && !issue.id.isEmpty())
    {
        // It was shared while the question was open
        deleteIssue(issue, parent);
        return;
    }
    const RsGxsId author = editorFor(issue, true);
    if (!issue.id.isEmpty() && author.isNull()) return;
    QString error;
    if (!mStore.remove(issue, &error))
    {
        QMessageBox::warning(parent, tr("BugShare"), error);
        return;
    }
    if (!issue.id.isEmpty()) publishFields(issue, author, BugShareSharing::hiddenFields(issue, true));
    if (!mSelectedKey.isEmpty() && !mStore.find(mSelectedKey, issue)) closeIssue();
    showChange();
}

// Shows a hidden issue again for everyone. Needs no question, because it can be hidden again.
void BugSharePage::unhideIssue(const BugShareIssue& version)
{
    BugShareIssue issue;
    if (!mStore.findHiddenId(version.id, issue)) return; // Somebody else was faster
    const RsGxsId author = editorFor(issue, true);
    if (author.isNull() || !mStore.unhide(issue.id)) return;
    publishFields(issue, author, BugShareSharing::hiddenFields(issue, false));
    showChange();
}

void BugSharePage::editSettings()
{
    BugShareSettingsDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) return;
    mShowHidden = BugShareSettingsDialog::showHiddenIssues();
    if (!mShowHidden && isHiddenIssueOpen()) closeIssue();
    if (mActiveProject >= 0) refresh();
}

bool BugSharePage::isHiddenIssueOpen() const
{
    return !mSelectedKey.isEmpty() && mPanel->originalIssue().hidden;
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
    const BugShareIssue previous = issue;
    issue.status = status;
    changeIssue(previous, issue, this);
}

// Changes the dates of an issue that was dragged on the timeline
void BugSharePage::scheduleIssue(const QString& key, const QDate& startDate, const QDate& dueDate)
{
    BugShareIssue issue;
    if (!leaveIssue() || !mStore.find(key, issue)) return;
    const BugShareIssue previous = issue;
    issue.startDate = startDate;
    issue.dueDate = dueDate;
    changeIssue(previous, issue, this);
}

bool BugSharePage::changeIssue(const BugShareIssue& before, const BugShareIssue& after, QWidget* parent)
{
    // Somebody else can have changed other fields meanwhile, so only the edited ones are replaced
    BugShareIssue current;
    if (!findCurrent(before, current))
    {
        QMessageBox::warning(parent, tr("BugShare"), before.id.isEmpty() ? tr("The selected issue no longer exists.") : tr("The selected issue was hidden."));
        return false;
    }
    if (!current.id.isEmpty() && editorFor(current).isNull())
    {
        QMessageBox::information(parent, tr("BugShare"), tr("Only the project owner, the reporter and the assignee can change this issue."));
        refresh();
        return false;
    }
    BugShareIssue issue = BugShareIssue::merged(current, before, after);
    if (!current.id.isEmpty()) ++issue.revision;
    BugShareActivity activity = newActivity(authorFor(current));
    activity.changes = BugShareActivity::changesBetween(current, issue);
    if (!activity.changes.isEmpty()) issue.activities.append(activity);
    QString error;
    if (!mStore.update(issue, &error))
    {
        QMessageBox::warning(parent, tr("BugShare"), error);
        return false;
    }
    if (!current.id.isEmpty()) publishChange(current, issue);
    else if (!current.projectId.isEmpty() && BugShareSharing::remainingBytes(current) < 0 && BugShareSharing::remainingBytes(issue) >= 0)
    {
        // It was too large to be shared until now
        mSkippedIssues.remove(issueName(issue));
        publishIssues();
    }
    showChange();
    if (current.labels != issue.labels) shareNewLabelColors(projectOf(issue));
    return true;
}

// Shows a change of the user everywhere. Forms with unsaved edits keep them.
void BugSharePage::showChange()
{
    refresh();
    BugShareIssue issue;
    if (!mSelectedKey.isEmpty() && !mPanel->isModified()) openIssue(mSelectedKey);
    else if (!mSelectedKey.isEmpty() && mStore.find(mSelectedKey, issue)) mActivity->setIssue(issue, RsGxsId());
    updateWindows();
}

void BugSharePage::openWindow(const BugShareIssue& version)
{
    for (const QPointer<BugShareIssueWindow>& window : mWindows)
    {
        BugShareIssue shown;
        if (!window || !findCurrent(window->panel()->originalIssue(), shown) || shown.projectId != version.projectId || shown.projectKey != version.projectKey || shown.key != version.key) continue;
        window->setWindowState(window->windowState() & ~Qt::WindowMinimized);
        window->raise();
        window->activateWindow();
        return;
    }
    QPointer<BugShareIssueWindow> window;
    // The window must exist before it can be used in its own save function
    const std::shared_ptr<QPointer<BugShareIssueWindow>> self = std::make_shared<QPointer<BugShareIssueWindow>>();
    window = new BugShareIssueWindow([this, self]() { return *self && saveWindow(*self); });
    *self = window;
    BugShareIssuePanel* panel = window->panel();
    BugShareActivityView* view = window->activityView();
    connect(panel, &BugShareIssuePanel::saveRequested, this, [this, window]() { saveWindow(window); });
    connect(panel, &BugShareIssuePanel::deleteRequested, this, [this, window, panel]() { deleteIssue(panel->originalIssue(), window); });
    connect(view, &BugShareActivityView::commentRequested, this, [this, view, panel]() { addComment(view, panel->originalIssue()); });
    connect(view, &BugShareActivityView::commitClicked, this, [this, panel](const QString& hash) { openCommit(panel->originalIssue(), hash); });
    connect(window, &BugShareIssueWindow::activated, this, [this, panel]() { markIssueRead(panel->originalIssue()); });
    mWindows.removeAll(QPointer<BugShareIssueWindow>());
    mWindows.append(window);
    showInWindow(window, version);
    window->show();
    removeNotices(version.projectId, version.id);
}

void BugSharePage::showInWindow(BugShareIssueWindow* window, const BugShareIssue& issue)
{
    window->setWindowTitle(issue.key + " " + issue.summary);
    window->activityView()->setIssue(issue, authorFor(issue));
    showCommitsOf(issue, window->activityView());
    window->panel()->setEpics(epicsOf(issue.projectId, issue.projectKey));
    const int project = projectOf(issue);
    window->panel()->setCircleMembers(project < 0 ? std::set<RsGxsId>() : circleMembers(mProjects[project]));
    window->panel()->setIssue(issue);
    window->panel()->setPermissions(issue.id.isEmpty() || !editorFor(issue).isNull(), issue.id.isEmpty() || !editorFor(issue, true).isNull());
}

bool BugSharePage::saveWindow(BugShareIssueWindow* window)
{
    BugShareIssuePanel* panel = window->panel();
    BugShareIssue issue;
    if (!changeIssue(panel->originalIssue(), panel->issue(), window) || !findCurrent(panel->originalIssue(), issue)) return false;
    showInWindow(window, issue);
    return true;
}

// Shows the current version of the issues in their windows. Windows of deleted and hidden issues are closed.
void BugSharePage::updateWindows(bool changedByOthers)
{
    const QList<QPointer<BugShareIssueWindow>> windows = mWindows;
    for (const QPointer<BugShareIssueWindow>& window : windows)
    {
        if (!window) continue;
        BugShareIssuePanel* panel = window->panel();
        BugShareIssue issue;
        if (!findCurrent(panel->originalIssue(), issue))
        {
            if (changedByOthers && panel->isModified())
            {
                const BugShareIssue edited = panel->issue();
                QTimer::singleShot(0, this, [this, edited]() { keepDeletedIssue(edited); });
            }
            window->discard();
            continue;
        }
        if (panel->isModified()) window->activityView()->setIssue(issue, RsGxsId());
        else showInWindow(window, issue);
        if (window->isActiveWindow() && !panel->isModified()) markIssueRead(issue);
    }
}

void BugSharePage::showIssueMenu(const QPoint& position)
{
    const QTableWidgetItem* item = mTable->itemAt(position);
    BugShareIssue issue;
    if (!item) return;
    const QString key = item->data(Qt::UserRole).toString();
    const bool hidden = !mStore.find(key, issue);
    if (hidden && (!mStore.findHidden(key, issue) || editorFor(issue, true).isNull())) return;
    QMenu* menu = new QMenu(mTable);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    if (hidden)
    {
        connect(menu->addAction(tr("Unhide %1 for everyone").arg(issue.key)), &QAction::triggered, this, [this, issue]() { unhideIssue(issue); });
        menu->popup(mTable->viewport()->mapToGlobal(position));
        return;
    }
    // The issue can change while the menu is open
    connect(menu->addAction(tr("Open %1 in a new window").arg(issue.key)), &QAction::triggered, this, [this, issue]()
    {
        BugShareIssue current;
        if (findCurrent(issue, current)) openWindow(current);
    });
    menu->popup(mTable->viewport()->mapToGlobal(position));
}

// A right click opens the menu and leaves the open issue as it is
bool BugSharePage::eventFilter(QObject* object, QEvent* event)
{
    if (mTable && object == mTable->viewport() && event->type() == QEvent::MouseButtonPress && static_cast<QMouseEvent*>(event)->button() == Qt::RightButton) return true;
    return MainPage::eventFilter(object, event);
}


void BugSharePage::openIssue(const QString& key)
{
    BugShareIssue issue;
    if (!mStore.find(key, issue) && !(mShowHidden && mStore.findHidden(key, issue)))
    {
        closeIssue();
        return;
    }
    if (mView == ViewCode)
    {
        // The Code page shows no issues, and its filter searches for commits
        const QSignalBlocker blocker(mFilter);
        mFilter->clear();
        showView(ViewIssues);
    }
    if (key != mSelectedKey) removeNotices(issue.projectId, issue.id);
    mSelectedKey = key;
    mActivity->setIssue(issue, authorFor(issue));
    showCommitsOf(issue, mActivity);
    mPanel->setEpics(activeEpics());
    mPanel->setCircleMembers(circleMembers(mProjects[mActiveProject]));
    mPanel->setIssue(issue);
    mPanel->setPermissions(issue.id.isEmpty() || !editorFor(issue).isNull(), issue.id.isEmpty() || !editorFor(issue, true).isNull());
    const bool opened = mActivity->isHidden();
    mPanelArea->show();
    mActivity->show();
    selectRow(key);
    // The list is lower now, after the layout
    if (opened) QTimer::singleShot(0, mTable, [this]() { if (mTable->currentItem()) mTable->scrollToItem(mTable->currentItem()); });
    markOpenIssueRead();
}

void BugSharePage::closeIssue()
{
    mSelectedKey.clear();
    mPanelArea->hide();
    mActivity->hide();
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
    return mActiveProject < 0 ? QList<BugShareIssue>() : epicsOf(idText(mProjects[mActiveProject].groupId), activeProjectKey());
}

QList<BugShareIssue> BugSharePage::epicsOf(const QString& projectId, const QString& projectKey) const
{
    QList<BugShareIssue> epics;
    for (const BugShareIssue& issue : mStore.all(projectId, projectKey))
    {
        if (issue.isEpic()) epics.append(issue);
    }
    return epics;
}

void BugSharePage::loadProjects()
{
    for (const QJsonValue& value : BugShareFile::load(PROJECTS_FILE).array())
    {
        const QJsonObject object = value.toObject();
        rsbugshare::BugShareProject project;
        project.name = object["name"].toString().toStdString();
        project.key = object["key"].toString().toStdString();
        project.description = object["description"].toString().toStdString();
        project.shared = object["public"].toBool();
        const std::string circleId = object["circle"].toString().toStdString();
        const std::string nodeGroupId = object["nodeGroup"].toString().toStdString();
        if (!circleId.empty())
        {
            project.distribution = RsGxsCircleType::EXTERNAL;
            project.circleId = RsGxsCircleId(circleId);
        }
        else if (!nodeGroupId.empty())
        {
            project.distribution = RsGxsCircleType::NODES_GROUP;
            project.nodeGroupId = RsNodeGroupId(nodeGroupId);
        }
        const std::string groupId = object["groupId"].toString().toStdString();
        if (!groupId.empty()) project.groupId = RsGxsGroupId(groupId);
        project.own = project.subscribed = !project.groupId.isNull();
        const std::string owner = object["owner"].toString().toStdString();
        if (!owner.empty()) project.ownerId = RsGxsId(owner);
        for (const QJsonValue& former : object["formerOwners"].toArray()) project.formerOwnerIds.insert(RsGxsId(former.toString().toStdString()));
        project.repositoryId = object["repository"].toString().toStdString();
        project.repositoryName = object["repositoryName"].toString().toStdString();
        mProjects.append(project);
    }
}

bool BugSharePage::saveProjects(QString* error) const
{
    QJsonArray array;
    for (const rsbugshare::BugShareProject& project : mProjects)
    {
        // GXS keeps the projects of others
        if (!project.groupId.isNull() && !project.own) continue;
        QJsonObject object;
        object["name"] = QString::fromStdString(project.name);
        object["key"] = QString::fromStdString(project.key);
        object["description"] = QString::fromStdString(project.description);
        object["public"] = project.shared; // Shared, but maybe only with a circle or node group
        if (project.distribution == RsGxsCircleType::EXTERNAL) object["circle"] = QString::fromStdString(project.circleId.toStdString());
        if (project.distribution == RsGxsCircleType::NODES_GROUP) object["nodeGroup"] = QString::fromStdString(project.nodeGroupId.toStdString());
        if (!project.ownerId.isNull()) object["owner"] = QString::fromStdString(project.ownerId.toStdString());
        QJsonArray formerOwners;
        for (const RsGxsId& former : project.formerOwnerIds) formerOwners.append(QString::fromStdString(former.toStdString()));
        if (!formerOwners.isEmpty()) object["formerOwners"] = formerOwners;
        if (!project.repositoryId.empty()) object["repository"] = QString::fromStdString(project.repositoryId);
        if (!project.repositoryName.empty()) object["repositoryName"] = QString::fromStdString(project.repositoryName);
        if (!project.groupId.isNull()) object["groupId"] = idText(project.groupId);
        array.append(object);
    }
    return BugShareFile::save(PROJECTS_FILE, QJsonDocument(array), error);
}
