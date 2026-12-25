/*******************************************************************************
 * BugShareActivity.h                                                          *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

struct BugShareIssue;

// Something that happened to an issue: a comment, a change of its fields, or its creation if there is neither
struct BugShareActivity
{
    struct Change
    {
        QString field; // Name of the field in BugShareIssue::toJson()
        QString from;
        QString to;
        QString fromId; // GXS identities, only for the assignee
        QString toId;
    };

    QString id;       // GXS message, empty until it is published
    QString authorId; // GXS identity of the person who did it
    QString author;   // Nickname at that time, if it is known
    QString time;
    QString comment;
    QString edited;   // Time of the last edit of the comment, empty if it is unchanged
    QString editId;   // GXS message of that edit
    int edits = 0;
    QList<Change> changes;
    bool unread = false;
    bool editUnread = false;

    bool isComment() const;
    QString authorName() const;
    // What happened, one text per change. They follow the name of the author: "changed the status from To do to Done"
    QStringList texts() const;
    // The longer texts before and after the change, empty if texts() already says everything
    QString details() const;

    // Fields that differ between two versions of an issue
    static QList<Change> changesBetween(const BugShareIssue& before, const BugShareIssue& after);
    static BugShareActivity creationOf(const BugShareIssue& issue);

    QJsonObject toJson() const;
    static BugShareActivity fromJson(const QJsonObject& object);
};
