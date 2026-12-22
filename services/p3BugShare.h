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

namespace rsbugshare
{
    class p3BugShare : public RsGenExchange, public RsBugShare
    {
    public:
        p3BugShare(RsGeneralDataService* data, RsNetworkExchangeService* network, RsGixs* ids);
        RsServiceInfo getServiceInfo() override;
        void service_tick() override {}
        bool publishProject(uint32_t& token, const BugShareProject& project);
        bool publishBug(uint32_t& token, const RsGxsGroupId& projectId, const BugShareBug& bug);
        bool getProjects(uint32_t token, std::vector<BugShareProject>& projects);
        bool getBugs(uint32_t token, std::vector<BugShareBug>& bugs);
        bool getAllProjects(std::vector<BugShareProject>& projects);
        bool subscribeProject(const RsGxsGroupId& projectId, bool subscribe);
    protected:
        void notifyChanges(std::vector<RsGxsNotify*>& changes) override;
    };
}
