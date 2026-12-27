/*******************************************************************************
 * p3BugShare.cpp                                                              *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "services/p3BugShare.h"
#include "gxs/rsgxsnetservice.h"
#include "retroshare/rsgxscircles.h"
#include "retroshare/rsgxsflags.h"
#include <algorithm>
#include <ctime>
#include <memory>

namespace rsbugshare
{
    RsBugShare* rsBugShare = nullptr;

    p3BugShare::p3BugShare(RsGeneralDataService* data, RsNetworkExchangeService* network, RsGixs* ids)
        : RsGenExchange(data, network, new RsGxsBugShareSerialiser(), RS_SERVICE_TYPE_BUGSHARE, ids, authenPolicy()), RsBugShare(static_cast<RsGxsIface&>(*this))
    {
    }

    void p3BugShare::setNetwork(RsGxsNetService* network)
    {
        mNetwork = network;
        setNetworkExchangeService(network);
    }

    // Everybody can report bugs, but every bug and every change must be signed by its author
    uint32_t p3BugShare::authenPolicy()
    {
        uint32_t policy = 0;
        const uint8_t flag = GXS_SERV::MSG_AUTHEN_ROOT_AUTHOR_SIGN | GXS_SERV::MSG_AUTHEN_CHILD_AUTHOR_SIGN;
        RsGenExchange::setAuthenPolicyFlag(flag, policy, RsGenExchange::PUBLIC_GRP_BITS);
        RsGenExchange::setAuthenPolicyFlag(flag, policy, RsGenExchange::RESTRICTED_GRP_BITS);
        RsGenExchange::setAuthenPolicyFlag(flag, policy, RsGenExchange::PRIVATE_GRP_BITS);
        return policy;
    }

    RsServiceInfo p3BugShare::getServiceInfo()
    {
        return RsServiceInfo(RS_SERVICE_TYPE_BUGSHARE, "bugshare", 1, 0, 1, 0);
    }

    bool p3BugShare::publishProject(uint32_t& token, const BugShareProject& project)
    {
        // GXS refuses a group without a name
        if (!project.shared || project.name.empty()) return false;
        const bool toCircle = project.distribution == RsGxsCircleType::EXTERNAL;
        const bool toNodes = project.distribution == RsGxsCircleType::NODES_GROUP;
        // Never publish more widely than the user has chosen
        if (toCircle ? project.circleId.isNull() : toNodes ? project.nodeGroupId.isNull() : project.distribution != RsGxsCircleType::PUBLIC) return false;
        RsGxsBugShareProjectItem* item = new RsGxsBugShareProjectItem;
        item->project = project;
        item->meta.mGroupId = project.groupId;
        item->meta.mGroupName = project.name;
        item->meta.mAuthorId = project.ownerId;
        item->meta.mGroupFlags = GXS_SERV::FLAG_PRIVACY_PUBLIC;
        item->meta.mCircleType = static_cast<uint32_t>(project.distribution);
        if (toCircle) item->meta.mCircleId = project.circleId;
        if (toNodes) item->meta.mInternalCircle = RsGxsCircleId(project.nodeGroupId);
        if (project.groupId.isNull()) publishGroup(token, item);
        else updateGroup(token, item);
        return true;
    }

    bool p3BugShare::publishBug(uint32_t& token, const BugShareBug& bug)
    {
        if (bug.projectId.isNull() || bug.authorId.isNull()) return false;
        RsGxsBugShareBugItem* item = new RsGxsBugShareBugItem;
        item->fields = bug.fields;
        item->meta.mGroupId = bug.projectId;
        item->meta.mParentId = bug.bugId;
        item->meta.mThreadId = bug.bugId;
        item->meta.mAuthorId = bug.authorId;
        publishMsg(token, item);
        return true;
    }

    bool p3BugShare::waitForProject(uint32_t token, RsGxsGroupId& projectId)
    {
        return waitToken(token) == RsTokenService::COMPLETE && acknowledgeGrp(token, projectId);
    }

    bool p3BugShare::waitForBug(uint32_t token, RsGxsMessageId& messageId)
    {
        RsGxsGrpMsgIdPair id;
        if (waitToken(token) != RsTokenService::COMPLETE || !acknowledgeMsg(token, id)) return false;
        messageId = id.second;
        return true;
    }

    bool p3BugShare::getAllProjects(std::vector<BugShareProject>& projects)
    {
        uint32_t token;
        RsTokReqOptions options;
        options.mReqType = GXS_REQUEST_TYPE_GROUP_DATA;
        if (!requestGroupInfo(token, options) || waitToken(token) != RsTokenService::COMPLETE) return false;

        std::vector<RsGxsGrpItem*> items;
        if (!getGroupData(token, items)) return false;
        for (RsGxsGrpItem* raw : items)
        {
            const std::unique_ptr<RsGxsGrpItem> owner(raw);
            const auto* item = dynamic_cast<const RsGxsBugShareProjectItem*>(raw);
            if (!item) continue;
            BugShareProject project = item->project;
            project.groupId = item->meta.mGroupId;
            project.ownerId = item->meta.mAuthorId;
            project.shared = true;
            project.distribution = static_cast<RsGxsCircleType>(item->meta.mCircleType);
            project.circleId = item->meta.mCircleId;
            project.nodeGroupId = RsNodeGroupId(item->meta.mInternalCircle);
            project.own = IS_GROUP_ADMIN(item->meta.mSubscribeFlags);
            project.subscribed = IS_GROUP_SUBSCRIBED(item->meta.mSubscribeFlags);
            projects.push_back(project);
        }
        return true;
    }

    bool p3BugShare::getBugs(const std::list<RsGxsGroupId>& projectIds, std::vector<BugShareBug>& bugs)
    {
        if (projectIds.empty()) return true;
        uint32_t token;
        RsTokReqOptions options;
        options.mReqType = GXS_REQUEST_TYPE_MSG_DATA;
        if (!requestMsgInfo(token, options, projectIds) || waitToken(token) != RsTokenService::COMPLETE) return false;

        GxsMsgDataMap data;
        if (!getMsgData(token, data)) return false;
        for (const auto& group : data)
        {
            rstime_t newest = 0;
            for (RsGxsMsgItem* raw : group.second)
            {
                const std::unique_ptr<RsGxsMsgItem> owner(raw);
                const auto* item = dynamic_cast<const RsGxsBugShareBugItem*>(raw);
                if (!item) continue;
                BugShareBug bug;
                bug.projectId = item->meta.mGroupId;
                bug.messageId = item->meta.mMsgId;
                bug.bugId = item->meta.mParentId;
                bug.authorId = item->meta.mAuthorId;
                bug.time = item->meta.mPublishTs;
                bug.fields = item->fields;
                bug.unread = IS_MSG_UNREAD(item->meta.mMsgStatus);
                newest = std::max(newest, bug.time);
                bugs.push_back(bug);
            }
            if (newest > 0) offerBugs(group.first, newest);
        }
        return true;
    }

    // Friends only get the messages of a group if the network service knows when the group changed last. It saves that
    // time in its configuration, which is lost if RetroShare crashes. Then nobody would ever get the existing bugs.
    void p3BugShare::offerBugs(const RsGxsGroupId& projectId, rstime_t newest)
    {
        if (!mNetwork) return;
        rstime_t groupTime = 0;
        rstime_t messageTime = 0;
        // The clock of another author can be ahead
        newest = std::min(newest, static_cast<rstime_t>(time(nullptr)));
        if (mNetwork->RsGxsNetService::getGroupServerUpdateTS(projectId, groupTime, messageTime) && messageTime < newest)
        {
            mNetwork->RsGxsNetService::stampMsgServerUpdateTS(projectId);
        }
    }

    // Friends ask for the messages of a project only after it has changed. With another distribution they can get messages
    // that were kept from them before, so they must ask again.
    void p3BugShare::offerAfterNewDistribution(RsGxsNotify* change)
    {
        const auto* group = dynamic_cast<const RsGxsGroupChange*>(change);
        if (!mNetwork || !group || change->getType() != RsGxsNotify::TYPE_UPDATED || !group->mOldGroupItem || !group->mNewGroupItem) return;
        const RsGroupMetaData& before = group->mOldGroupItem->meta;
        const RsGroupMetaData& after = group->mNewGroupItem->meta;
        if (before.mCircleType == after.mCircleType && before.mCircleId == after.mCircleId && before.mInternalCircle == after.mInternalCircle) return;
        mNetwork->RsGxsNetService::stampMsgServerUpdateTS(after.mGroupId);
    }

    bool p3BugShare::markRead(const RsGxsGroupId& projectId, const std::vector<RsGxsMessageId>& messageIds)
    {
        // All are started before the first is waited for, so that GXS saves them together
        std::vector<uint32_t> tokens;
        for (const RsGxsMessageId& messageId : messageIds)
        {
            uint32_t token = 0;
            setMsgStatusFlags(token, RsGxsGrpMsgIdPair(projectId, messageId), 0, GXS_SERV::GXS_MSG_STATUS_UNPROCESSED | GXS_SERV::GXS_MSG_STATUS_GUI_UNREAD | GXS_SERV::GXS_MSG_STATUS_GUI_NEW);
            tokens.push_back(token);
        }
        bool success = true;
        for (uint32_t token : tokens)
        {
            RsGxsMessageId messageId;
            success = waitForBug(token, messageId) && success;
        }
        return success;
    }

    bool p3BugShare::subscribeProject(const RsGxsGroupId& projectId, bool subscribe)
    {
        uint32_t token;
        RsGxsGroupId changed;
        return RsGenExchange::subscribeToGroup(token, projectId, subscribe) && waitForProject(token, changed);
    }

    void p3BugShare::notifyChanges(std::vector<RsGxsNotify*>& changes)
    {
        bool changed = false;
        for (RsGxsNotify* change : changes)
        {
            // Statistics change often and are not shown
            changed = changed || change->getType() != RsGxsNotify::TYPE_STATISTICS_CHANGED;
            offerAfterNewDistribution(change);
            delete change;
        }
        changes.clear();
        if (!changed || !rsEvents) return;
        const RsEventType type = static_cast<RsEventType>(rsEvents->getDynamicEventType(BUGSHARE_EVENT_TYPE_NAME));
        rsEvents->postEvent(std::make_shared<BugShareEvent>(type));
    }
}
