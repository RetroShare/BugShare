/*******************************************************************************
 * BugShareActivity.cpp                                                        *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareActivity.h"
#include "BugShareIssue.h"
#include <QCoreApplication>
#include <QJsonArray>
#include <QLocale>

namespace
{
    const int MAX_VALUE_LENGTH = 80;
    const int MAX_DETAILS_LENGTH = 1500;

    QString tr(const char* text)
    {
        return QCoreApplication::translate("BugShareActivity", text);
    }

    QString shortened(const QString& text, int length)
    {
        return text.size() > length ? text.left(length) + QChar(0x2026) : text;
    }

    QString quoted(const QString& text)
    {
        return QChar(0x201c) + shortened(text.simplified(), MAX_VALUE_LENGTH) + QChar(0x201d);
    }

    QString displayValue(const QString& field, const QString& value)
    {
        if (field == "summary" || field == "labels") return quoted(value);
        if (field == "startDate" || field == "dueDate") return QLocale().toString(QDate::fromString(value, Qt::ISODate), QLocale::ShortFormat);
        if (field == "epicKey") return value;
        return BugShareIssue::displayName(value);
    }

    QString fieldName(const QString& field)
    {
        if (field == "summary") return tr("the summary");
        if (field == "description") return tr("the description");
        if (field == "type") return tr("the type");
        if (field == "status") return tr("the status");
        if (field == "priority") return tr("the priority");
        if (field == "severity") return tr("the severity");
        if (field == "labels") return tr("the labels");
        if (field == "epicKey") return tr("the epic");
        if (field == "startDate") return tr("the start date");
        if (field == "dueDate") return tr("the due date");
        return field;
    }
}

bool BugShareActivity::isComment() const
{
    return !comment.isEmpty();
}

QString BugShareActivity::authorName() const
{
    const QString name = BugShareIssue::identityName(authorId, author);
    return name.isEmpty() ? tr("Unknown") : name;
}

QStringList BugShareActivity::texts() const
{
    // Who has not read the comment yet does not need to know that it was edited
    if (isComment()) return {(editUnread && !unread ? tr("edited a comment: %1") : tr("commented: %1")).arg(quoted(comment))};
    if (changes.isEmpty()) return {tr("created this issue")};
    QStringList result;
    for (const Change& change : changes)
    {
        // The values are put in together, because they can contain a %1
        if (change.field == "assigneeId")
        {
            const QString name = BugShareIssue::identityName(change.toId, change.to);
            if (name.isEmpty()) result.append(tr("removed the assignee"));
            else if (change.toId == authorId && !authorId.isEmpty()) result.append(tr("assigned this issue to themselves"));
            else result.append(tr("assigned this issue to %1").arg(name));
        }
        else if (change.field == "hidden") result.append(change.to.isEmpty() ? tr("unhid this issue") : tr("hid this issue for everyone"));
        else if (change.field == "description") result.append(change.to.isEmpty() ? tr("removed the description") : tr("changed the description"));
        else if (change.to.isEmpty()) result.append(tr("removed %1").arg(fieldName(change.field)));
        else if (change.from.isEmpty()) result.append(tr("set %1 to %2").arg(fieldName(change.field), displayValue(change.field, change.to)));
        else result.append(tr("changed %1 from %2 to %3").arg(fieldName(change.field), displayValue(change.field, change.from), displayValue(change.field, change.to)));
    }
    return result;
}

QString BugShareActivity::details() const
{
    for (const Change& change : changes)
    {
        if (change.field != "description") continue;
        const QString none = tr("(empty)");
        return tr("Before:") + "\n" + (change.from.isEmpty() ? none : shortened(change.from, MAX_DETAILS_LENGTH)) + "\n\n"
            + tr("After:") + "\n" + (change.to.isEmpty() ? none : shortened(change.to, MAX_DETAILS_LENGTH));
    }
    return QString();
}

QList<BugShareActivity::Change> BugShareActivity::changesBetween(const BugShareIssue& before, const BugShareIssue& after)
{
    QList<Change> result;
    const QJsonObject from = before.toJson();
    const QJsonObject to = after.toJson();
    for (const char* field : {"status", "assigneeId", "priority", "severity", "type", "summary", "description", "labels", "epicKey", "startDate", "dueDate"})
    {
        if (from[field] == to[field]) continue;
        Change change{field, from[field].toString(), to[field].toString(), QString(), QString()};
        if (change.field == "assigneeId")
        {
            change = {field, before.assignee, after.assignee, before.assigneeId, after.assigneeId};
        }
        result.append(change);
    }
    return result;
}

BugShareActivity BugShareActivity::creationOf(const BugShareIssue& issue)
{
    BugShareActivity activity;
    activity.id = issue.id;
    activity.authorId = issue.reporterId;
    activity.author = issue.reporter;
    activity.time = issue.created;
    return activity;
}

QJsonObject BugShareActivity::toJson() const
{
    QJsonArray list;
    for (const Change& change : changes)
    {
        QJsonObject object{{"field", change.field}, {"from", change.from}, {"to", change.to}};
        if (!change.fromId.isEmpty()) object["fromId"] = change.fromId;
        if (!change.toId.isEmpty()) object["toId"] = change.toId;
        list.append(object);
    }
    QJsonObject object{{"authorId", authorId}, {"author", author}, {"time", time}};
    if (isComment()) object["comment"] = comment; else object["changes"] = list;
    if (!edited.isEmpty()) object["edited"] = edited;
    return object;
}

BugShareActivity BugShareActivity::fromJson(const QJsonObject& object)
{
    BugShareActivity activity;
    activity.authorId = object["authorId"].toString();
    activity.author = object["author"].toString();
    activity.time = object["time"].toString();
    activity.comment = object["comment"].toString();
    activity.edited = object["edited"].toString();
    for (const QJsonValue& value : object["changes"].toArray())
    {
        const QJsonObject change = value.toObject();
        activity.changes.append({change["field"].toString(), change["from"].toString(), change["to"].toString(), change["fromId"].toString(), change["toId"].toString()});
    }
    return activity;
}
