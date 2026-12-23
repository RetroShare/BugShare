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
#include <QStringList>

struct BugShareIssue
{
    QString key;
    QString projectKey;
    QString summary;
    QString description;
    QString type;
    QString status;
    QString priority;
    QString severity;
    QString reporter;   // Nickname when the bug was created
    QString reporterId; // GXS identity of the reporter
    QString assignee;
    QString labels;
    QString created;
    QString updated;

    QJsonObject toJson() const;
    static BugShareIssue fromJson(const QJsonObject& object);

    // Current nickname of the reporter, or the stored one if the identity is unknown
    QString reporterName() const;

    // Values as they are stored. Use displayName() to show them.
    static const QStringList& statuses();
    static const QStringList& priorities();
    static const QStringList& severities();
    static QString displayName(const QString& value);
};
