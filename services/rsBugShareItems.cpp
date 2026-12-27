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
#include <sstream>

namespace rsbugshare
{
    namespace
    {
        // The former owners and the repository are sent as entries of the label colors. RetroShare cuts off unknown data at the end of a
        // received project, so with fields of their own, older versions would pass on a project with a wrong signature.
        // A label can not have a comma, and older versions skip the entries because they are no colors.
        const char* const FORMER_OWNERS = "former,owners";
        const char* const REPOSITORY_ID = "retrogit,repository";
        const char* const REPOSITORY_NAME = "retrogit,name";

        std::string joinIds(const std::set<RsGxsId>& ids)
        {
            std::string text;
            for (const RsGxsId& id : ids) text += (text.empty() ? "" : ",") + id.toStdString();
            return text;
        }

        std::set<RsGxsId> splitIds(const std::string& text)
        {
            std::set<RsGxsId> ids;
            std::istringstream stream(text);
            for (std::string part; std::getline(stream, part, ',');)
            {
                const RsGxsId id(part);
                if (!id.isNull()) ids.insert(id);
            }
            return ids;
        }
    }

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
        std::map<std::string, std::string> labelColors = project.labelColors;
        if (!project.formerOwnerIds.empty()) labelColors[FORMER_OWNERS] = joinIds(project.formerOwnerIds);
        if (!project.repositoryId.empty()) labelColors[REPOSITORY_ID] = project.repositoryId;
        if (!project.repositoryName.empty()) labelColors[REPOSITORY_NAME] = project.repositoryName;
        RsTypeSerializer::serial_process(job, context, labelColors, "project.labelColors");
        if (job != RsGenericSerializer::DESERIALIZE) return;
        project.formerOwnerIds = splitIds(labelColors[FORMER_OWNERS]);
        project.repositoryId = labelColors[REPOSITORY_ID];
        project.repositoryName = labelColors[REPOSITORY_NAME];
        for (const char* name : {FORMER_OWNERS, REPOSITORY_ID, REPOSITORY_NAME}) labelColors.erase(name);
        project.labelColors = labelColors;
    }

    void RsGxsBugShareBugItem::clear()
    {
        fields.clear();
    }

    void RsGxsBugShareBugItem::serial_process(RsGenericSerializer::SerializeJob job, RsGenericSerializer::SerializeContext& context)
    {
        RsTypeSerializer::serial_process(job, context, fields, "fields");
    }
}
