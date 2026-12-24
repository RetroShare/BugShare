/*******************************************************************************
 * rsBugShareItems.h                                                           *
 *                                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify        *
 * it under the terms of the GNU Affero General Public License as published    *
 * by the Free Software Foundation, either version 3 of the License, or        *
 * (at your option) any later version.                                         *
 *******************************************************************************/
#pragma once

#include "interface/rsBugShare.h"
#include "rsitems/rsgxsitems.h"
#include "rsitems/rsserviceids.h"

namespace rsbugshare
{
    class RsGxsBugShareProjectItem : public RsGxsGrpItem
    {
    public:
        RsGxsBugShareProjectItem() : RsGxsGrpItem(RS_SERVICE_TYPE_BUGSHARE, RS_PKT_SUBTYPE_BUGSHARE_PROJECT) {}
        void clear() override;
        void serial_process(RsGenericSerializer::SerializeJob, RsGenericSerializer::SerializeContext&) override;
        BugShareProject project;
    };

    class RsGxsBugShareBugItem : public RsGxsMsgItem
    {
    public:
        RsGxsBugShareBugItem() : RsGxsMsgItem(RS_SERVICE_TYPE_BUGSHARE, RS_PKT_SUBTYPE_BUGSHARE_BUG) {}
        void clear() override;
        void serial_process(RsGenericSerializer::SerializeJob, RsGenericSerializer::SerializeContext&) override;
        std::map<std::string, std::string> fields;
    };

    class RsGxsBugShareSerialiser : public RsServiceSerializer
    {
    public:
        RsGxsBugShareSerialiser() : RsServiceSerializer(RS_SERVICE_TYPE_BUGSHARE) {}
        RsItem* create_item(uint16_t service, uint8_t subtype) const override;
    };
}
