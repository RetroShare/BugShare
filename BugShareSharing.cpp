/*******************************************************************************
 * BugShareSharing.cpp                                                         *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                    *
 *******************************************************************************/
#include "BugShareSharing.h"
#include <QDateTime>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <algorithm>

using rsbugshare::BugShareBug;
using rsbugshare::BugShareProject;

namespace
{
    // Names of the fields are the same as in BugShareIssue::toJson(), except for these
    const char* const FIELD_KEY = "key";
    const char* const FIELD_CREATED = "created";
    const char* const FIELD_EPIC_ID = "epicId";
    const char* const FIELD_REVISION = "revision";
    const char* const FIELD_DELETED = "deleted";
    const char* const CHANGEABLE_FIELDS[] = {"summary", "description", "type", "status", "priority", "severity", "assignee", "assigneeId", "labels", "startDate", "dueDate"};
    const int MAX_REVISION = 1000000000;

    QString field(const BugShareBug& bug, const char* name)
    {
        const auto it = bug.fields.find(name);
        return it == bug.fields.end() ? QString() : QString::fromStdString(it->second);
    }

    int revision(const BugShareBug& bug)
    {
        return qBound(0, field(bug, FIELD_REVISION).toInt(), MAX_REVISION);
    }

    QRegularExpression keyFormat(const QString& projectKey)
    {
        return QRegularExpression("^" + QRegularExpression::escape(projectKey) + "-[0-9]{1,9}$");
    }

    QString isoTime(rstime_t time)
    {
        return QDateTime::fromSecsSinceEpoch(time, Qt::UTC).toString(Qt::ISODate);
    }

    void applyFields(const BugShareBug& bug, QJsonObject& object)
    {
        for (const char* name : CHANGEABLE_FIELDS)
        {
            if (bug.fields.count(name)) object[name] = field(bug, name);
        }
        if (bug.fields.count(FIELD_EPIC_ID)) object[FIELD_EPIC_ID] = field(bug, FIELD_EPIC_ID);
    }

    // Changes in the order they were made. The clocks of two computers can differ, so the revision goes first.
    bool isEarlier(const BugShareBug* a, const BugShareBug* b)
    {
        if (revision(*a) != revision(*b)) return revision(*a) < revision(*b);
        if (a->time != b->time) return a->time < b->time;
        return a->messageId < b->messageId;
    }
}

std::map<std::string, std::string> BugShareSharing::newFields(const BugShareIssue& issue, const QString& epicId)
{
    std::map<std::string, std::string> fields;
    const QJsonObject object = issue.toJson();
    for (const char* name : CHANGEABLE_FIELDS) fields[name] = object[name].toString().toStdString();
    fields[FIELD_KEY] = issue.key.toStdString();
    fields[FIELD_CREATED] = issue.created.toStdString();
    fields[FIELD_EPIC_ID] = epicId.toStdString();
    return fields;
}

std::map<std::string, std::string> BugShareSharing::changedFields(const BugShareIssue& before, const BugShareIssue& after, const QString& epicId)
{
    std::map<std::string, std::string> fields;
    const QJsonObject from = before.toJson();
    const QJsonObject to = after.toJson();
    for (const char* name : CHANGEABLE_FIELDS)
    {
        if (from[name] != to[name]) fields[name] = to[name].toString().toStdString();
    }
    if (before.epicKey != after.epicKey) fields[FIELD_EPIC_ID] = epicId.toStdString();
    if (!fields.empty()) fields[FIELD_REVISION] = std::to_string(qMin(before.revision, MAX_REVISION - 1) + 1);
    return fields;
}

std::map<std::string, std::string> BugShareSharing::deletedFields(const BugShareIssue& issue)
{
    return {{FIELD_DELETED, "1"}, {FIELD_REVISION, std::to_string(qMin(issue.revision, MAX_REVISION - 1) + 1)}};
}

QList<BugShareIssue> BugShareSharing::issues(const BugShareProject& project, const std::vector<BugShareBug>& bugs)
{
    std::vector<const BugShareBug*> roots;
    std::map<RsGxsMessageId, std::vector<const BugShareBug*>> changes;
    for (const BugShareBug& bug : bugs)
    {
        if (bug.projectId != project.groupId) continue;
        if (bug.bugId.isNull()) roots.push_back(&bug);
        else changes[bug.bugId].push_back(&bug);
    }
    std::sort(roots.begin(), roots.end(), isEarlier);

    const QString projectKey = QString::fromStdString(project.key);
    const QRegularExpression format = keyFormat(projectKey);
    QList<BugShareIssue> result;
    QHash<QString, QString> epicIds; // Epic ID by issue ID
    QHash<QString, QString> keys;    // Key by issue ID
    QSet<QString> usedKeys;
    for (const BugShareBug* root : roots)
    {
        QJsonObject object;
        applyFields(*root, object);
        rstime_t updated = root->time;
        int latestRevision = 0;
        bool unread = root->unread;
        bool deleted = false;
        std::vector<const BugShareBug*>& issueChanges = changes[root->messageId];
        std::sort(issueChanges.begin(), issueChanges.end(), isEarlier);
        for (const BugShareBug* change : issueChanges)
        {
            const bool full = change->authorId == project.ownerId || change->authorId == root->authorId;
            if (!full && change->authorId.toStdString() != object["assigneeId"].toString().toStdString()) continue;
            if (full && change->fields.count(FIELD_DELETED)) deleted = true;
            applyFields(*change, object);
            updated = qMax(updated, change->time);
            latestRevision = revision(*change);
            unread = unread || change->unread;
        }
        if (deleted) continue;

        BugShareIssue issue = BugShareIssue::fromJson(object);
        issue.id = QString::fromStdString(root->messageId.toStdString());
        issue.projectId = QString::fromStdString(project.groupId.toStdString());
        issue.projectKey = projectKey;
        issue.reporterId = QString::fromStdString(root->authorId.toStdString());
        issue.revision = latestRevision;
        issue.unread = unread;
        // An issue can be older than its message if the project was shared later
        const QDateTime created = QDateTime::fromString(field(*root, FIELD_CREATED), Qt::ISODate);
        issue.created = created.isValid() && created.toSecsSinceEpoch() < root->time ? isoTime(created.toSecsSinceEpoch()) : isoTime(root->time);
        issue.updated = isoTime(updated);

        // Two people can use the same key at the same time. The later issue gets an addition.
        issue.key = field(*root, FIELD_KEY);
        if (!format.match(issue.key).hasMatch()) issue.key = projectKey + "-" + issue.id.left(6);
        if (usedKeys.contains(issue.key)) issue.key += "-" + issue.id.left(6);
        usedKeys.insert(issue.key);
        keys.insert(issue.id, issue.key);
        epicIds.insert(issue.id, object[FIELD_EPIC_ID].toString());
        result.append(issue);
    }
    for (BugShareIssue& issue : result)
    {
        if (!issue.isEpic()) issue.epicKey = keys.value(epicIds.value(issue.id));
    }
    return result;
}

int BugShareSharing::lastNumber(const BugShareProject& project, const std::vector<BugShareBug>& bugs)
{
    BugShareIssue issue;
    issue.projectKey = QString::fromStdString(project.key);
    const QRegularExpression format = keyFormat(issue.projectKey);
    std::vector<int> numbers;
    for (const BugShareBug& bug : bugs)
    {
        if (bug.projectId != project.groupId || !bug.bugId.isNull()) continue;
        issue.key = field(bug, FIELD_KEY);
        numbers.push_back(format.match(issue.key).hasMatch() ? issue.keyNumber() : 0);
    }
    int last = 0;
    for (const int number : numbers)
    {
        if (BugShareIssue::isCountedNumber(number, static_cast<int>(numbers.size()))) last = qMax(last, number);
    }
    return last;
}
