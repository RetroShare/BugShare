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

#include <string>
#include "retroshare/rsgxsifacehelper.h"

namespace rsbugshare
{
    static const uint16_t RS_SERVICE_TYPE_BUGSHARE = 0xc6e6;
    static const uint8_t RS_PKT_SUBTYPE_BUGSHARE_PROJECT = 0x02;
    static const uint8_t RS_PKT_SUBTYPE_BUGSHARE_BUG = 0x03;

    struct BugShareProject
    {
        RsGxsGroupId groupId;
        RsGxsId ownerId;
        std::string name;
        std::string key;
        std::string description;
        bool publicProject = false;
    };

    struct BugShareBug
    {
        std::string summary;
        std::string description;
        std::string priority;
        std::string severity;
        std::string status;
        std::string assignee;
        std::string labels;
        std::string projectKey;
    };

    class RsBugShare : public RsGxsIfaceHelper
    {
    public:
        explicit RsBugShare(RsGxsIface& gxs) : RsGxsIfaceHelper(gxs) {}
        virtual ~RsBugShare() = default;
    };
}
