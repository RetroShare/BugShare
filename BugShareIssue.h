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

#include "BugShareActivity.h"
#include <QDate>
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
    QString assignee;   // Nickname when the bug was assigned, or a name typed in an older version
    QString assigneeId; // GXS identity of the assignee, empty if there is none
    QString labels;
    QString epicKey;    // Epic the issue belongs to, empty if there is none
    QDate startDate;    // Invalid if it is not set
    QDate dueDate;
    QString created;
    QString updated;
    QList<BugShareActivity> activities; // Comments and changes, oldest first. Not in toJson().

    // Only used in projects that are shared through GXS
    QString projectId;  // GXS group of the project
    QString id;         // GXS message of the issue, empty until it is published
    int revision = 0;   // Number of the latest change
    bool unread = false; // New or changed by somebody else, and not opened yet
    bool isNew = false; // The issue itself is unread, and not only a change
    bool hidden = false; // Hidden for everyone by the project owner or the reporter

    QJsonObject toJson() const;
    static BugShareIssue fromJson(const QJsonObject& object);

    bool isEpic() const;

    // Number in the key, or 0 if it has none. A key with an addition, such as BUG-5-a1b2c3, has the number 5.
    int keyNumber() const;
    // Numbers far above the number of issues were not given by counting, and must not make the following keys as high
    static bool isCountedNumber(int number, int issueCount);

    // Returns current with the fields that differ between before and after set as in after
    static BugShareIssue merged(const BugShareIssue& current, const BugShareIssue& before, const BugShareIssue& after);

    // Nickname of an identity, or storedName if the identity is unknown
    static QString identityName(const QString& id, const QString& storedName = QString());

    // Current nicknames, or the stored ones if the identity is unknown
    QString reporterName() const;
    QString assigneeName() const;

    // Values as they are stored. Use displayName() to show them.
    static const QStringList& types();
    static const QStringList& statuses();
    static const QStringList& priorities();
    static const QStringList& severities();
    static QString displayName(const QString& value);
    static QString typeIconPath(const QString& type);
};
