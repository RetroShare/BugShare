/*******************************************************************************
 * interface/rsBugShare.h                                                      *
 *                                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>            *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as                  *
 * published by the Free Software Foundation, either version 3 of the          *
 * License, or (at your option) any later version.                              *
 *                                                                             *
 * This program is distributed in the hope that it will be useful,             *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of              *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the                *
 * GNU Affero General Public License for more details.                         *
 *                                                                             *
 * You should have received a copy of the GNU Affero General Public License    *
 * along with this program. If not, see <https://www.gnu.org/licenses/>.       *
 *******************************************************************************/
#pragma once

#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "retroshare/rsevents.h"
#include "retroshare/rsgxscircles.h"
#include "retroshare/rsgxsifacehelper.h"

namespace rsbugshare
{
    static const uint16_t RS_SERVICE_TYPE_BUGSHARE = 0xc6e6;
    static const uint8_t RS_PKT_SUBTYPE_BUGSHARE_PROJECT = 0x02;
    static const uint8_t RS_PKT_SUBTYPE_BUGSHARE_BUG = 0x03;

    // Name for RsEvents::getDynamicEventType()
    static const char* const BUGSHARE_EVENT_TYPE_NAME = "BUGSHARE";

    // Posted when a project or a bug was received, published or changed
    struct BugShareEvent : RsEvent
    {
        explicit BugShareEvent(RsEventType type) : RsEvent(type) {}
    };

    struct BugShareProject
    {
        RsGxsGroupId groupId; // Null while the project is only on this computer
        RsGxsId ownerId;
        std::set<RsGxsId> formerOwnerIds; // Earlier identities of the owner, whose changes still count
        std::string name;
        std::string key;
        std::string description;
        std::map<std::string, std::string> labelColors; // Colors like #1f845a by lower case label
        // RetroGit repository with the code of the project, chosen by the owner. The ID can also be BugShareRepositories::NO_REPOSITORY.
        std::string repositoryId;
        std::string repositoryName; // For those who do not have the repository
        bool shared = false; // False while the project must stay on this computer

        // Who can receive a shared project
        RsGxsCircleType distribution = RsGxsCircleType::PUBLIC; // PUBLIC, EXTERNAL or NODES_GROUP
        RsGxsCircleId circleId; // For EXTERNAL
        RsNodeGroupId nodeGroupId; // For NODES_GROUP, only known to the owner

        bool hasSameDistribution(const BugShareProject& other) const
        {
            return distribution == other.distribution && circleId == other.circleId && nodeGroupId == other.nodeGroupId;
        }

        bool hasOwner(const RsGxsId& id) const
        {
            return id == ownerId || formerOwnerIds.count(id) > 0;
        }

        // Not sent to others
        bool own = false;
        bool subscribed = false;
        int lastNumber = 0; // Highest number in the keys of the issues, with the deleted ones
    };

    // A new bug, or a later change of a bug. A change only has the fields that are different.
    struct BugShareBug
    {
        RsGxsGroupId projectId;
        RsGxsMessageId messageId;
        RsGxsMessageId bugId; // Bug that is changed, null for a new bug
        RsGxsId authorId;
        rstime_t time = 0;
        std::map<std::string, std::string> fields;
        bool unread = false; // Received and not seen yet, not sent to others
    };

    class RsBugShare : public RsGxsIfaceHelper
    {
    public:
        explicit RsBugShare(RsGxsIface& gxs) : RsGxsIfaceHelper(gxs) {}
        virtual ~RsBugShare() = default;

        // Publishes a new project, or an own project again if it has a group ID
        virtual bool publishProject(uint32_t& token, const BugShareProject& project) = 0;
        virtual bool publishBug(uint32_t& token, const BugShareBug& bug) = 0;

        // These wait for the result. Do not call them from the GUI thread.
        virtual bool waitForProject(uint32_t token, RsGxsGroupId& projectId) = 0;
        virtual bool waitForBug(uint32_t token, RsGxsMessageId& messageId) = 0;
        virtual bool getAllProjects(std::vector<BugShareProject>& projects) = 0;
        virtual bool getBugs(const std::list<RsGxsGroupId>& projectIds, std::vector<BugShareBug>& bugs) = 0;
        virtual bool subscribeProject(const RsGxsGroupId& projectId, bool subscribe) = 0;
        virtual bool markRead(const RsGxsGroupId& projectId, const std::vector<RsGxsMessageId>& messageIds) = 0;
    };

    // Null while the service is not running
    extern RsBugShare* rsBugShare;
}
