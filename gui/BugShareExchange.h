/*******************************************************************************
 * BugShareExchange.h                                                          *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                    *
 *******************************************************************************/
#pragma once
#include <QList>
#include <QObject>
#include <QTimer>
#include <functional>
#include <map>
#include <vector>
#include <retroshare/rsevents.h>
#include "BugShareIssue.h"
#include "interface/rsBugShare.h"

// Lets the page use the GXS service without waiting for it.
// All functions, callbacks and signals belong to the GUI thread.
class BugShareExchange : public QObject
{
    Q_OBJECT
public:
    explicit BugShareExchange(QObject* parent);
    ~BugShareExchange() override;

    // The callbacks get an empty ID, or false, if it failed
    void publishProject(const rsbugshare::BugShareProject& project, const std::function<void(const QString& projectId)>& done);
    void publishBug(const rsbugshare::BugShareBug& bug, const std::function<void(const QString& messageId)>& done);
    void subscribe(const RsGxsGroupId& projectId, bool subscribe, const std::function<void(bool success)>& done);
    // One issue with its changes, or everything that was received for the project if there is no issue ID
    void markRead(const RsGxsGroupId& projectId, const RsGxsMessageId& issueId = RsGxsMessageId());
signals:
    // All known projects and the issues of the subscribed ones, at the start and after every change
    void loaded(const QList<rsbugshare::BugShareProject>& projects, const QList<BugShareIssue>& issues);
private:
    void load();
    // Runs work in another thread and then done in the GUI thread
    void run(const std::function<void()>& work, const std::function<void()>& done);

    QTimer mTimer;
    RsEventsHandlerId_t mEventHandlerId = 0;
    bool mLoading = false;
    int mPublishing = 0;
    std::map<RsGxsGroupId, std::map<RsGxsMessageId, std::vector<RsGxsMessageId>>> mUnread; // Messages by project and issue
};
