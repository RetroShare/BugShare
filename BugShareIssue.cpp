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
#include <QCoreApplication>
#include <retroshare/rsidentity.h>

namespace
{
    const char* const TYPES[] = {
        QT_TRANSLATE_NOOP("BugShareIssue", "Bug"),
        QT_TRANSLATE_NOOP("BugShareIssue", "Feature"),
        QT_TRANSLATE_NOOP("BugShareIssue", "Task"),
        QT_TRANSLATE_NOOP("BugShareIssue", "Epic")
    };
    const char* const STATUSES[] = {
        QT_TRANSLATE_NOOP("BugShareIssue", "To do"),
        QT_TRANSLATE_NOOP("BugShareIssue", "In progress"),
        QT_TRANSLATE_NOOP("BugShareIssue", "In review"),
        QT_TRANSLATE_NOOP("BugShareIssue", "Done")
    };
    const char* const PRIORITIES[] = {
        QT_TRANSLATE_NOOP("BugShareIssue", "Highest"),
        QT_TRANSLATE_NOOP("BugShareIssue", "High"),
        QT_TRANSLATE_NOOP("BugShareIssue", "Medium"),
        QT_TRANSLATE_NOOP("BugShareIssue", "Low"),
        QT_TRANSLATE_NOOP("BugShareIssue", "Lowest")
    };
    const char* const SEVERITIES[] = {
        QT_TRANSLATE_NOOP("BugShareIssue", "Critical"),
        QT_TRANSLATE_NOOP("BugShareIssue", "High"),
        QT_TRANSLATE_NOOP("BugShareIssue", "Medium"),
        QT_TRANSLATE_NOOP("BugShareIssue", "Low")
    };

    template<size_t N> QStringList toList(const char* const (&values)[N])
    {
        QStringList list;
        for (const char* value : values) list.append(QString::fromLatin1(value));
        return list;
    }
}

const QStringList& BugShareIssue::types()
{
    static const QStringList list = toList(TYPES);
    return list;
}

const QStringList& BugShareIssue::statuses()
{
    static const QStringList list = toList(STATUSES);
    return list;
}

const QStringList& BugShareIssue::priorities()
{
    static const QStringList list = toList(PRIORITIES);
    return list;
}

const QStringList& BugShareIssue::severities()
{
    static const QStringList list = toList(SEVERITIES);
    return list;
}

QString BugShareIssue::displayName(const QString& value)
{
    return QCoreApplication::translate("BugShareIssue", value.toUtf8().constData());
}

QString BugShareIssue::typeIconPath(const QString& type)
{
    if (!types().contains(type)) return QString();
    return ":/bugshare/gui/images/type-" + type.toLower() + ".png";
}

int BugShareIssue::keyNumber() const
{
    const QString prefix = projectKey + "-";
    return key.startsWith(prefix) ? qMax(0, key.mid(prefix.size()).section('-', 0, 0).toInt()) : 0;
}

bool BugShareIssue::isCountedNumber(int number, int issueCount)
{
    return number <= issueCount + 1000;
}

bool BugShareIssue::isEpic() const
{
    return type == "Epic";
}

QString BugShareIssue::identityName(const QString& id, const QString& storedName)
{
    if (rsIdentity && !id.isEmpty())
    {
        RsIdentityDetails details;
        if (rsIdentity->getIdDetails(RsGxsId(id.toStdString()), details))
        {
            return QString::fromUtf8(details.mNickname.c_str());
        }
    }
    return storedName.isEmpty() ? id : storedName;
}

QString BugShareIssue::reporterName() const
{
    return identityName(reporterId, reporter);
}

QString BugShareIssue::assigneeName() const
{
    return identityName(assigneeId, assignee);
}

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
    object["severity"] = severity;
    object["reporter"] = reporter;
    object["reporterId"] = reporterId;
    object["assignee"] = assignee;
    object["assigneeId"] = assigneeId;
    object["labels"] = labels;
    object["epicKey"] = epicKey;
    object["startDate"] = startDate.toString(Qt::ISODate);
    object["dueDate"] = dueDate.toString(Qt::ISODate);
    object["created"] = created;
    object["updated"] = updated;
    object["projectId"] = projectId;
    object["id"] = id;
    object["revision"] = revision;
    if (hidden) object["hidden"] = true;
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
    issue.status = object["status"].toString();
    // Bugs created before the shared status list used "Open"
    if (issue.status.isEmpty() || issue.status == "Open") issue.status = statuses().first();
    issue.priority = object["priority"].toString("Medium");
    issue.severity = object["severity"].toString("Medium");
    issue.reporter = object["reporter"].toString();
    issue.reporterId = object["reporterId"].toString();
    issue.assignee = object["assignee"].toString();
    issue.assigneeId = object["assigneeId"].toString();
    issue.labels = object["labels"].toString();
    issue.epicKey = object["epicKey"].toString();
    issue.startDate = QDate::fromString(object["startDate"].toString(), Qt::ISODate);
    issue.dueDate = QDate::fromString(object["dueDate"].toString(), Qt::ISODate);
    issue.created = object["created"].toString();
    issue.updated = object["updated"].toString(issue.created);
    issue.projectId = object["projectId"].toString();
    issue.id = object["id"].toString();
    issue.revision = object["revision"].toInt();
    issue.hidden = object["hidden"].toBool();
    return issue;
}

BugShareIssue BugShareIssue::merged(const BugShareIssue& current, const BugShareIssue& before, const BugShareIssue& after)
{
    QJsonObject result = current.toJson();
    const QJsonObject from = before.toJson();
    const QJsonObject to = after.toJson();
    for (auto it = to.begin(); it != to.end(); ++it)
    {
        if (it.value() != from[it.key()]) result[it.key()] = it.value();
    }
    BugShareIssue issue = fromJson(result);
    issue.activities = current.activities;
    return issue;
}
