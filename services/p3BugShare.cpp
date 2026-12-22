/*******************************************************************************
 * p3BugShare.cpp                                                              *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "services/p3BugShare.h"

namespace rsbugshare
{
    p3BugShare::p3BugShare(RsGeneralDataService* data, RsNetworkExchangeService* network, RsGixs* ids)
        : RsGenExchange(data, network, new RsGxsBugShareSerialiser(), RS_SERVICE_TYPE_BUGSHARE, ids, 0), RsBugShare(static_cast<RsGxsIface&>(*this))
    {
    }

    RsServiceInfo p3BugShare::getServiceInfo()
    {
        return RsServiceInfo(RS_SERVICE_TYPE_BUGSHARE, "bugshare", 1, 0, 1, 0);
    }

    bool p3BugShare::publishProject(uint32_t& token, const BugShareProject& project)
    {
        RsGxsBugShareProjectItem* item = new RsGxsBugShareProjectItem;
        item->project = project;
        publishGroup(token, item);
        return true;
    }

    bool p3BugShare::publishBug(uint32_t& token, const RsGxsGroupId& projectId, const BugShareBug& bug)
    {
        RsGxsBugShareBugItem* item = new RsGxsBugShareBugItem;
        item->bug = bug;
        item->meta.mGroupId = projectId;
        publishMsg(token, item);
        return true;
    }

    bool p3BugShare::getProjects(uint32_t token, std::vector<BugShareProject>& projects)
    {
        std::vector<RsGxsGrpItem*> items;
        if (!getGroupData(token, items)) return false;
        for (RsGxsGrpItem* raw : items)
        {
            if (auto* item = dynamic_cast<RsGxsBugShareProjectItem*>(raw)) { item->project.groupId = item->meta.mGroupId; projects.push_back(item->project); }
            delete raw;
        }
        return true;
    }

    bool p3BugShare::getBugs(uint32_t token, std::vector<BugShareBug>& bugs)
    {
        GxsMsgDataMap data;
        if (!getMsgData(token, data)) return false;
        for (auto& group : data)
        {
            for (RsGxsMsgItem* raw : group.second)
            {
                if (auto* item = dynamic_cast<RsGxsBugShareBugItem*>(raw)) bugs.push_back(item->bug);
                delete raw;
            }
        }
        return true;
    }

    bool p3BugShare::getAllProjects(std::vector<BugShareProject>& projects)
    {
        uint32_t token;
        RsTokReqOptions options;
        options.mReqType = GXS_REQUEST_TYPE_GROUP_DATA;
        if (!requestGroupInfo(token, options) || waitToken(token) != RsTokenService::COMPLETE) return false;
        return getProjects(token, projects);
    }

    bool p3BugShare::subscribeProject(const RsGxsGroupId& projectId, bool subscribe)
    {
        uint32_t token;
        return RsGenExchange::subscribeToGroup(token, projectId, subscribe) && waitToken(token) == RsTokenService::COMPLETE;
    }

    void p3BugShare::notifyChanges(std::vector<RsGxsNotify*>& changes)
    {
        for (RsGxsNotify* change : changes) delete change;
        changes.clear();
    }
}
