/*******************************************************************************
 * BugShareIssue.h                                                             *
 *                                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify        *
 * it under the terms of the GNU Affero General Public License as published    *
 * by the Free Software Foundation, either version 3 of the License, or        *
 * (at your option) any later version.                                         *
 *******************************************************************************/
#pragma once

#include <QJsonObject>
#include <QString>

struct BugShareIssue
{
    QString key;
    QString projectKey;
    QString summary;
    QString description;
    QString type;
    QString status;
    QString priority;
    QString reporter;
    QString assignee;
    QString labels;
    QString created;
    QString updated;

    QJsonObject toJson() const;
    static BugShareIssue fromJson(const QJsonObject& object);
};
