/*******************************************************************************
 * BugShareSharing.cpp                                                         *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                    *
 *******************************************************************************/
#include "BugShareSharing.h"
#include <QCoreApplication>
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
    const char* const FIELD_HIDDEN = "deleted"; // Its name is older than the option to show hidden issues
    const char* const FIELD_UNHIDDEN = "unhidden"; // Versions without this feature ignore it
    const char* const CHANGEABLE_FIELDS[] = {"summary", "description", "type", "status", "priority", "severity", "assignee", "assigneeId", "labels", "startDate", "dueDate"};
    const char* const FIELD_COMMENT = "comment";
    // An edit does not use the fields "comment" and "revision", so versions without this feature ignore it
    const char* const FIELD_EDITED_ID = "editedCommentId";
    const char* const FIELD_EDITED_TEXT = "editedComment";
    const char* const FIELD_EDIT_NUMBER = "editNumber";
    const int MAX_REVISION = 1000000000;
    // RetroShare's MAX_ALLOWED_GXS_MESSAGE_SIZE in gxs/rsgxsnetservice.cc. Larger messages are saved, but friends never get them.
    const int MAX_MESSAGE_SIZE = 199000;
    const int MESSAGE_OVERHEAD = 1000; // More than enough for the headers and the names and lengths of the fields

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

    // An issue or comment can be older than its message if the project was shared later
    QString createdTime(const BugShareBug& bug)
    {
        const QDateTime created = QDateTime::fromString(field(bug, FIELD_CREATED), Qt::ISODate);
        return isoTime(created.isValid() ? qMin<rstime_t>(created.toSecsSinceEpoch(), bug.time) : bug.time);
    }

    BugShareActivity toActivity(const BugShareBug& bug)
    {
        BugShareActivity activity;
        activity.id = QString::fromStdString(bug.messageId.toStdString());
        activity.authorId = QString::fromStdString(bug.authorId.toStdString());
        activity.time = isoTime(bug.time);
        activity.unread = bug.unread;
        return activity;
    }

    int editNumber(const BugShareBug& bug)
    {
        return qBound(0, field(bug, FIELD_EDIT_NUMBER).toInt(), MAX_REVISION);
    }

    // The issue with the message ID of its epic instead of the key, which is not known before all issues are read
    BugShareIssue withEpicId(const QJsonObject& object)
    {
        BugShareIssue issue = BugShareIssue::fromJson(object);
        issue.epicKey = object[FIELD_EPIC_ID].toString();
        return issue;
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

int BugShareSharing::remainingBytes(const BugShareIssue& issue)
{
    // The size in UTF-8 counts, in which many letters need more than one byte
    qint64 size = MESSAGE_OVERHEAD;
    for (const auto& field : newFields(issue, QString())) size += static_cast<qint64>(field.second.size());
    return static_cast<int>(MAX_MESSAGE_SIZE - size);
}

bool BugShareSharing::isTooLarge(const BugShareIssue& before, const BugShareIssue& after)
{
    const int remaining = remainingBytes(after);
    return remaining < 0 && remaining < remainingBytes(before);
}

std::map<std::string, std::string> BugShareSharing::hiddenFields(const BugShareIssue& issue, bool hidden)
{
    return {{hidden ? FIELD_HIDDEN : FIELD_UNHIDDEN, "1"}, {FIELD_REVISION, std::to_string(qMin(issue.revision, MAX_REVISION - 1) + 1)}};
}

std::map<std::string, std::string> BugShareSharing::commentFields(const BugShareActivity& comment)
{
    return {{FIELD_COMMENT, comment.comment.toStdString()}, {FIELD_CREATED, comment.time.toStdString()}};
}

std::map<std::string, std::string> BugShareSharing::editedCommentFields(const BugShareActivity& comment)
{
    return {{FIELD_EDITED_ID, comment.id.toStdString()}, {FIELD_EDITED_TEXT, comment.comment.toStdString()}, {FIELD_EDIT_NUMBER, std::to_string(qMin(comment.edits, MAX_REVISION))}};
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
    QHash<QString, QString> keys;    // Key by issue ID, without the hidden issues
    QSet<QString> usedKeys;
    for (const BugShareBug* root : roots)
    {
        QJsonObject object;
        applyFields(*root, object);
        rstime_t updated = root->time;
        int latestRevision = 0;
        bool unread = root->unread;
        bool hidden = false;
        QList<BugShareActivity> activities;
        std::vector<const BugShareBug*> commentEdits;
        std::vector<const BugShareBug*>& issueChanges = changes[root->messageId];
        std::sort(issueChanges.begin(), issueChanges.end(), isEarlier);
        for (const BugShareBug* change : issueChanges)
        {
            if (change->fields.count(FIELD_EDITED_ID))
            {
                commentEdits.push_back(change);
                continue;
            }
            if (change->fields.count(FIELD_COMMENT))
            {
                BugShareActivity activity = toActivity(*change);
                activity.comment = field(*change, FIELD_COMMENT).trimmed();
                activity.time = createdTime(*change);
                if (!activity.isComment()) continue;
                activities.append(activity);
                updated = qMax(updated, change->time);
                unread = unread || change->unread;
                continue;
            }
            const bool full = project.hasOwner(change->authorId) || change->authorId == root->authorId;
            if (!full && change->authorId.toStdString() != object["assigneeId"].toString().toStdString()) continue;
            const bool wasHidden = hidden;
            if (full && change->fields.count(FIELD_HIDDEN)) hidden = true;
            else if (full && change->fields.count(FIELD_UNHIDDEN)) hidden = false;
            const BugShareIssue before = withEpicId(object);
            applyFields(*change, object);
            BugShareActivity activity = toActivity(*change);
            activity.changes = BugShareActivity::changesBetween(before, withEpicId(object));
            if (hidden != wasHidden) activity.changes.append({"hidden", wasHidden ? "1" : "", hidden ? "1" : "", QString(), QString()});
            if (!activity.changes.isEmpty()) activities.append(activity);
            updated = qMax(updated, change->time);
            latestRevision = revision(*change);
            unread = unread || change->unread;
        }

        // The last edit counts. They are read after all comments, because the clocks of two computers can differ.
        std::stable_sort(commentEdits.begin(), commentEdits.end(), [](const BugShareBug* a, const BugShareBug* b) { return editNumber(*a) < editNumber(*b); });
        for (const BugShareBug* edit : commentEdits)
        {
            const QString commentId = field(*edit, FIELD_EDITED_ID);
            const QString authorId = QString::fromStdString(edit->authorId.toStdString());
            const QString text = field(*edit, FIELD_EDITED_TEXT).trimmed();
            const auto comment = std::find_if(activities.begin(), activities.end(), [&commentId](const BugShareActivity& activity) { return activity.isComment() && activity.id == commentId; });
            if (comment == activities.end() || comment->authorId != authorId || text.isEmpty()) continue;
            comment->comment = text;
            comment->edited = isoTime(edit->time);
            comment->editId = QString::fromStdString(edit->messageId.toStdString());
            comment->edits = editNumber(*edit);
            comment->editUnread = edit->unread;
            updated = qMax(updated, edit->time);
            unread = unread || edit->unread;
        }

        BugShareIssue issue = BugShareIssue::fromJson(object);
        issue.id = QString::fromStdString(root->messageId.toStdString());
        issue.projectId = QString::fromStdString(project.groupId.toStdString());
        issue.projectKey = projectKey;
        issue.reporterId = QString::fromStdString(root->authorId.toStdString());
        issue.revision = latestRevision;
        issue.hidden = hidden;
        issue.unread = unread;
        issue.isNew = root->unread;
        issue.created = createdTime(*root);
        issue.updated = isoTime(updated);
        std::stable_sort(activities.begin(), activities.end(), [](const BugShareActivity& a, const BugShareActivity& b) { return a.time < b.time; });
        issue.activities = activities;

        issue.key = field(*root, FIELD_KEY);
        if (!format.match(issue.key).hasMatch()) issue.key = projectKey + "-" + issue.id.left(6);
        epicIds.insert(issue.id, object[FIELD_EPIC_ID].toString());
        result.append(issue);
    }
    // Two people can use the same key at the same time. The later issue gets an addition, or the hidden one.
    for (const bool hidden : {false, true})
    {
        for (BugShareIssue& issue : result)
        {
            if (issue.hidden != hidden) continue;
            if (usedKeys.contains(issue.key)) issue.key += "-" + issue.id.left(6);
            usedKeys.insert(issue.key);
            if (!hidden) keys.insert(issue.id, issue.key);
        }
    }
    for (BugShareIssue& issue : result)
    {
        if (!issue.isEpic()) issue.epicKey = keys.value(epicIds.value(issue.id));
        for (BugShareActivity& activity : issue.activities)
        {
            for (BugShareActivity::Change& change : activity.changes)
            {
                if (change.field != "epicKey") continue;
                // The epic can be hidden meanwhile
                if (!change.from.isEmpty()) change.from = keys.value(change.from, QCoreApplication::translate("BugShareActivity", "a hidden epic"));
                if (!change.to.isEmpty()) change.to = keys.value(change.to, QCoreApplication::translate("BugShareActivity", "a hidden epic"));
            }
        }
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
