/*******************************************************************************
 * p3BugShare.h                                                                *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include "interface/rsBugShare.h"
#include "services/rsBugShareItems.h"
#include "gxs/rsgenexchange.h"
#include <vector>

class RsGxsNetService;

namespace rsbugshare
{
    class p3BugShare : public RsGenExchange, public RsBugShare
    {
    public:
        p3BugShare(RsGeneralDataService* data, RsNetworkExchangeService* network, RsGixs* ids);
        void setNetwork(RsGxsNetService* network);
        RsServiceInfo getServiceInfo() override;
        void service_tick() override {}
        bool publishProject(uint32_t& token, const BugShareProject& project) override;
        bool publishBug(uint32_t& token, const BugShareBug& bug) override;
        bool waitForProject(uint32_t token, RsGxsGroupId& projectId) override;
        bool waitForBug(uint32_t token, RsGxsMessageId& messageId) override;
        bool getAllProjects(std::vector<BugShareProject>& projects) override;
        bool getBugs(const std::list<RsGxsGroupId>& projectIds, std::vector<BugShareBug>& bugs) override;
        bool subscribeProject(const RsGxsGroupId& projectId, bool subscribe) override;
        bool markRead(const RsGxsGroupId& projectId, const std::vector<RsGxsMessageId>& messageIds) override;
    protected:
        void notifyChanges(std::vector<RsGxsNotify*>& changes) override;
    private:
        static uint32_t authenPolicy();
        void offerBugs(const RsGxsGroupId& projectId, rstime_t newest);
        void offerAfterNewDistribution(RsGxsNotify* change);

        RsGxsNetService* mNetwork = nullptr;
    };
}
