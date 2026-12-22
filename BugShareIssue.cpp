/*******************************************************************************
 * BugShareIssue.cpp                                                           *
 *                                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify        *
 * it under the terms of the GNU Affero General Public License as published    *
 * by the Free Software Foundation, either version 3 of the License, or        *
 * (at your option) any later version.                                         *
 *******************************************************************************/
#include "BugShareIssue.h"

QJsonObject BugShareIssue::toJson() const
{
    QJsonObject object;
    object["key"] = key;
    object["projectKey"] = projectKey;
    object["summary"] = summary;
    object["description"] = description;
    object["type"] = type;
    object["status"] = status;
    object["priority"] = priority;
    object["reporter"] = reporter;
    object["assignee"] = assignee;
    object["labels"] = labels;
    object["created"] = created;
    object["updated"] = updated;
    return object;
}

BugShareIssue BugShareIssue::fromJson(const QJsonObject& object)
{
    BugShareIssue issue;
    issue.key = object["key"].toString();
    issue.projectKey = object["projectKey"].toString();
    issue.summary = object["summary"].toString();
    issue.description = object["description"].toString();
    issue.type = object["type"].toString("Bug");
    issue.status = object["status"].toString("Open");
    issue.priority = object["priority"].toString("Medium");
    issue.reporter = object["reporter"].toString();
    issue.assignee = object["assignee"].toString();
    issue.labels = object["labels"].toString();
    issue.created = object["created"].toString();
    issue.updated = object["updated"].toString(issue.created);
    return issue;
}
