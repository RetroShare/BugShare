/*******************************************************************************
 * BugShareExchange.cpp                                                        *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                    *
 *******************************************************************************/
#include "BugShareExchange.h"
#include "BugShareSharing.h"
#include <QPointer>
#include <memory>
#include <util/qtthreadsutils.h>
#include <util/rsthreads.h>

using namespace rsbugshare;

namespace
{
    const int LOAD_DELAY = 400; // ms, so that many changes cause one load
    const int RETRY_DELAY = 5000; // ms, after a load that failed
}

BugShareExchange::BugShareExchange(QObject* parent) : QObject(parent)
{
    mTimer.setSingleShot(true);
    mTimer.setInterval(LOAD_DELAY);
    connect(&mTimer, &QTimer::timeout, this, &BugShareExchange::load);
    if (rsEvents)
    {
        const RsEventType type = static_cast<RsEventType>(rsEvents->getDynamicEventType(BUGSHARE_EVENT_TYPE_NAME));
        const QPointer<BugShareExchange> self(this);
        rsEvents->registerEventsHandler([self](std::shared_ptr<const RsEvent>)
        {
            RsQThreadUtils::postToObject([self]() { if (self) self->mTimer.start(); }, qApp);
        }, mEventHandlerId, type);
    }
    mTimer.start();
}

BugShareExchange::~BugShareExchange()
{
    if (rsEvents) rsEvents->unregisterEventsHandler(mEventHandlerId);
}

void BugShareExchange::run(const std::function<void()>& work, const std::function<void()>& done)
{
    const QPointer<BugShareExchange> self(this);
    RsThread::async([self, work, done]()
    {
        work();
        RsQThreadUtils::postToObject([self, done]() { if (self) done(); }, qApp);
    });
}

void BugShareExchange::load()
{
    // While something is published the page already shows it, but GXS does not have it yet
    if (!rsBugShare || mLoading || mPublishing > 0)
    {
        if (rsBugShare) mTimer.start();
        return;
    }
    struct Result
    {
        bool success = false;
        std::vector<BugShareProject> projects;
        std::vector<BugShareBug> bugs;
    };
    const std::shared_ptr<Result> result = std::make_shared<Result>();
    mLoading = true;
    run([result]()
    {
        RsBugShare* service = rsBugShare;
        if (!service || !service->getAllProjects(result->projects)) return;
        std::list<RsGxsGroupId> ids;
        for (const BugShareProject& project : result->projects)
        {
            if (project.own || project.subscribed) ids.push_back(project.groupId);
        }
        result->success = service->getBugs(ids, result->bugs);
    },
    [this, result]()
    {
        mLoading = false;
        // The timer runs if there was a change meanwhile
        if (mPublishing > 0 || !result->success)
        {
            if (mPublishing > 0) mTimer.start();
            else QTimer::singleShot(RETRY_DELAY, this, &BugShareExchange::load);
            return;
        }
        mUnread.clear();
        for (const BugShareBug& bug : result->bugs)
        {
            if (bug.unread) mUnread[bug.projectId][bug.bugId.isNull() ? bug.messageId : bug.bugId].push_back(bug.messageId);
        }
        QList<BugShareProject> projects;
        QList<BugShareIssue> issues;
        for (BugShareProject& project : result->projects)
        {
            project.lastNumber = BugShareSharing::lastNumber(project, result->bugs);
            projects.append(project);
            issues.append(BugShareSharing::issues(project, result->bugs));
        }
        emit loaded(projects, issues);
    });
}

void BugShareExchange::publishProject(const BugShareProject& project, const std::function<void(const QString&)>& done)
{
    // Started here and not in the other thread, so that changes keep their order
    uint32_t token = 0;
    const bool started = rsBugShare && rsBugShare->publishProject(token, project);
    const std::shared_ptr<RsGxsGroupId> id = std::make_shared<RsGxsGroupId>();
    ++mPublishing;
    run([started, token, id]()
    {
        RsBugShare* service = rsBugShare;
        if (!started || !service || !service->waitForProject(token, *id)) id->clear();
    },
    [this, id, done]()
    {
        --mPublishing;
        mTimer.start();
        done(id->isNull() ? QString() : QString::fromStdString(id->toStdString()));
    });
}

void BugShareExchange::publishBug(const BugShareBug& bug, const std::function<void(const QString&)>& done)
{
    uint32_t token = 0;
    const bool started = rsBugShare && rsBugShare->publishBug(token, bug);
    const std::shared_ptr<RsGxsMessageId> id = std::make_shared<RsGxsMessageId>();
    ++mPublishing;
    run([started, token, id]()
    {
        RsBugShare* service = rsBugShare;
        if (!started || !service || !service->waitForBug(token, *id)) id->clear();
    },
    [this, id, done]()
    {
        --mPublishing;
        mTimer.start();
        done(id->isNull() ? QString() : QString::fromStdString(id->toStdString()));
    });
}

void BugShareExchange::subscribe(const RsGxsGroupId& projectId, bool subscribe, const std::function<void(bool)>& done)
{
    const std::shared_ptr<bool> success = std::make_shared<bool>(false);
    run([projectId, subscribe, success]()
    {
        RsBugShare* service = rsBugShare;
        *success = service && service->subscribeProject(projectId, subscribe);
    },
    [this, success, done]()
    {
        mTimer.start();
        done(*success);
    });
}

void BugShareExchange::markRead(const RsGxsGroupId& projectId, const RsGxsMessageId& issueId)
{
    const auto project = mUnread.find(projectId);
    if (project == mUnread.end()) return;
    std::vector<RsGxsMessageId> messageIds;
    for (auto issue = project->second.begin(); issue != project->second.end();)
    {
        if (!issueId.isNull() && issue->first != issueId)
        {
            ++issue;
            continue;
        }
        messageIds.insert(messageIds.end(), issue->second.begin(), issue->second.end());
        issue = project->second.erase(issue);
    }
    if (messageIds.empty()) return;
    ++mPublishing; // A load that is running still has them as unread
    run([projectId, messageIds]()
    {
        RsBugShare* service = rsBugShare;
        if (service) service->markRead(projectId, messageIds);
    },
    [this]()
    {
        --mPublishing;
        mTimer.start();
    });
}
