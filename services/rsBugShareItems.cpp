/*******************************************************************************
 * rsBugShareItems.cpp                                                         *
 *                                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify        *
 * it under the terms of the GNU Affero General Public License as published    *
 * by the Free Software Foundation, either version 3 of the License, or        *
 * (at your option) any later version.                                         *
 *******************************************************************************/
#include "services/rsBugShareItems.h"
#include "serialiser/rstypeserializer.h"

namespace rsbugshare
{
    RsItem* RsGxsBugShareSerialiser::create_item(uint16_t service, uint8_t subtype) const
    {
        if (service != RS_SERVICE_TYPE_BUGSHARE) return nullptr;
        if (subtype == RS_PKT_SUBTYPE_BUGSHARE_PROJECT) return new RsGxsBugShareProjectItem();
        if (subtype == RS_PKT_SUBTYPE_BUGSHARE_BUG) return new RsGxsBugShareBugItem();
        return nullptr;
    }

    void RsGxsBugShareProjectItem::clear()
    {
        project = BugShareProject();
    }

    void RsGxsBugShareProjectItem::serial_process(RsGenericSerializer::SerializeJob job, RsGenericSerializer::SerializeContext& context)
    {
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_NAME, project.name, "project.name");
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_KEY, project.key, "project.key");
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_DESCR, project.description, "project.description");
        RsTypeSerializer::serial_process(job, context, project.publicProject, "project.publicProject");
    }

    void RsGxsBugShareBugItem::clear()
    {
        bug = BugShareBug();
    }

    void RsGxsBugShareBugItem::serial_process(RsGenericSerializer::SerializeJob job, RsGenericSerializer::SerializeContext& context)
    {
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_NAME, bug.summary, "bug.summary");
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_DESCR, bug.description, "bug.description");
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_CATEGORY, bug.priority, "bug.priority");
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_HASH_TAG, bug.severity, "bug.severity");
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_DESCR, bug.status, "bug.status");
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_NAME, bug.assignee, "bug.assignee");
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_HASH_TAG, bug.labels, "bug.labels");
        RsTypeSerializer::serial_process(job, context, TLV_TYPE_STR_KEY, bug.projectKey, "bug.projectKey");
    }
}
