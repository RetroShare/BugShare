/*******************************************************************************
 * BugShareStore.cpp                                                           *
 *                                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify        *
 * it under the terms of the GNU Affero General Public License as published    *
 * by the Free Software Foundation, either version 3 of the License, or        *
 * (at your option) any later version.                                         *
 *******************************************************************************/
#include "BugShareStore.h"
#include "BugShareFile.h"
#include "BugShareSharing.h"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QObject>
#include <QSet>

namespace
{
    const char* const ISSUES_FILE = "bugshare_issues.json";
    const char* const ACTIVITIES = "activities";
    const char* const DELETED_FILE = "bugshare_deleted.json";

    // previous is the issue before the change, or an empty one if the issue is new
    bool isValid(const BugShareIssue& previous, const BugShareIssue& issue, QString* error)
    {
        QString problem;
        if (issue.summary.trimmed().isEmpty()) problem = QObject::tr("Summary is required.");
        else if (issue.startDate.isValid() && issue.dueDate.isValid() && issue.dueDate < issue.startDate) problem = QObject::tr("The due date is before the start date.");
        // Also in projects that are not shared, because they can be shared later
        else if (BugShareSharing::isTooLarge(previous, issue)) problem = QObject::tr("The issue is too large for a message of RetroShare. Shorten the description by %1 bytes.").arg(-BugShareSharing::remainingBytes(issue));
        if (error && !problem.isEmpty()) *error = problem;
        return problem.isEmpty();
    }
}

BugShareStore::BugShareStore()
{
    load();
}

void BugShareStore::setProject(const QString& projectId, const QString& projectKey)
{
    mProjectId = projectId;
    mProjectKey = projectKey;
}

QList<BugShareIssue> BugShareStore::all() const
{
    return all(mProjectId, mProjectKey);
}

QList<BugShareIssue> BugShareStore::all(const QString& projectId, const QString& projectKey) const
{
    QList<BugShareIssue> issues;
    for (const BugShareIssue& issue : mIssues)
    {
        if (issue.projectId == projectId && issue.projectKey == projectKey) issues.append(issue);
    }
    return issues;
}

int BugShareStore::indexOf(const QString& projectId, const QString& projectKey, const QString& key) const
{
    for (int i = 0; i < mIssues.size(); ++i)
    {
        const BugShareIssue& issue = mIssues[i];
        if (issue.key == key && issue.projectId == projectId && issue.projectKey == projectKey) return i;
    }
    return -1;
}

bool BugShareStore::find(const QString& key, BugShareIssue& issue) const
{
    const int index = indexOf(mProjectId, mProjectKey, key);
    if (index < 0) return false;
    issue = mIssues[index];
    return true;
}

bool BugShareStore::findId(const QString& id, BugShareIssue& issue) const
{
    for (const BugShareIssue& candidate : mIssues)
    {
        if (id.isEmpty() || candidate.id != id) continue;
        issue = candidate;
        return true;
    }
    return false;
}

bool BugShareStore::findCurrent(const BugShareIssue& version, BugShareIssue& issue) const
{
    if (findId(version.id, issue)) return true;
    const int index = indexOf(version.projectId, version.projectKey, version.key);
    if (index < 0) return false;
    issue = mIssues[index];
    return true;
}

QString BugShareStore::nextKey(const QString& projectId, const QString& projectKey) const
{
    int number = qMax(mDeletedNumbers.value(projectId.isEmpty() ? projectKey : projectId), mPublishedNumbers.value(projectId));
    for (const BugShareIssue& issue : mIssues)
    {
        if (issue.projectId == projectId && issue.projectKey == projectKey) number = qMax(number, issue.keyNumber());
    }
    return projectKey + "-" + QString::number(number + 1);
}

bool BugShareStore::add(BugShareIssue issue, QString* error)
{
    issue.projectId = mProjectId;
    issue.projectKey = mProjectKey;
    if (!isValid(BugShareIssue(), issue, error)) return false;
    issue.key = nextKey(mProjectId, mProjectKey);
    issue.created = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    issue.updated = issue.created;
    const QList<BugShareIssue> previous = mIssues;
    mIssues.append(issue);
    if (save(error)) return true;
    mIssues = previous;
    return false;
}

bool BugShareStore::update(const BugShareIssue& issue, QString* error)
{
    const int index = indexOf(issue.projectId, issue.projectKey, issue.key);
    if (index < 0)
    {
        if (error) *error = QObject::tr("The selected issue no longer exists.");
        return false;
    }
    const BugShareIssue previous = mIssues[index];
    if (!isValid(previous, issue, error)) return false;
    mIssues[index] = issue;
    mIssues[index].updated = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    if (!issue.id.isEmpty() || save(error)) return true;
    mIssues[index] = previous;
    return false;
}

bool BugShareStore::remove(const BugShareIssue& removed, QString* error)
{
    const int index = indexOf(removed.projectId, removed.projectKey, removed.key);
    if (index < 0)
    {
        if (error) *error = QObject::tr("The selected issue no longer exists.");
        return false;
    }
    if (!keepNumber(mIssues[index], error)) return false;
    const QList<BugShareIssue> previous = mIssues;
    BugShareIssue hidden = mIssues.takeAt(index);
    for (BugShareIssue& issue : mIssues)
    {
        if (issue.projectId == removed.projectId && issue.projectKey == removed.projectKey && issue.epicKey == removed.key) issue.epicKey.clear();
    }
    if (save(error))
    {
        if (hidden.id.isEmpty()) return true;
        hidden.hidden = true;
        ++hidden.revision;
        mHiddenIssues.append(hidden);
        return true;
    }
    mIssues = previous;
    return false;
}

QList<BugShareIssue> BugShareStore::hiddenIssues() const
{
    QList<BugShareIssue> issues;
    for (const BugShareIssue& issue : mHiddenIssues)
    {
        if (issue.projectId == mProjectId && issue.projectKey == mProjectKey) issues.append(issue);
    }
    return issues;
}

bool BugShareStore::findHidden(const QString& key, BugShareIssue& issue) const
{
    for (const BugShareIssue& candidate : hiddenIssues())
    {
        if (candidate.key != key) continue;
        issue = candidate;
        return true;
    }
    return false;
}

bool BugShareStore::findHiddenId(const QString& id, BugShareIssue& issue) const
{
    for (const BugShareIssue& candidate : mHiddenIssues)
    {
        if (id.isEmpty() || candidate.id != id) continue;
        issue = candidate;
        return true;
    }
    return false;
}

bool BugShareStore::unhide(const QString& id)
{
    for (int i = 0; i < mHiddenIssues.size(); ++i)
    {
        if (id.isEmpty() || mHiddenIssues[i].id != id) continue;
        BugShareIssue issue = mHiddenIssues.takeAt(i);
        issue.hidden = false;
        ++issue.revision;
        mIssues.append(issue);
        return true;
    }
    return false;
}

// Remembers the number of an issue that is deleted, because a new issue must not get the same key
bool BugShareStore::keepNumber(const BugShareIssue& issue, QString* error)
{
    const int number = issue.keyNumber();
    if (!issue.id.isEmpty())
    {
        // GXS keeps the messages of a hidden issue, so this is only needed until they are loaded again
        if (BugShareIssue::isCountedNumber(number, all(issue.projectId, issue.projectKey).size())) mPublishedNumbers[issue.projectId] = qMax(number, mPublishedNumbers.value(issue.projectId));
        return true;
    }
    const QString project = issue.projectId.isEmpty() ? issue.projectKey : issue.projectId;
    if (number <= mDeletedNumbers.value(project)) return true;
    const QHash<QString, int> previous = mDeletedNumbers;
    mDeletedNumbers[project] = number;
    if (saveDeletedNumbers(error)) return true;
    mDeletedNumbers = previous;
    return false;
}

void BugShareStore::setPublishedIssues(const QList<BugShareIssue>& issues, const QHash<QString, int>& lastNumbers)
{
    mPublishedNumbers = lastNumbers;
    QList<BugShareIssue> unpublished;
    for (const BugShareIssue& issue : mIssues)
    {
        if (issue.id.isEmpty()) unpublished.append(issue);
    }
    mIssues.clear();
    mHiddenIssues.clear();
    QSet<QString> hiddenKeys;
    for (const BugShareIssue& issue : issues)
    {
        (issue.hidden ? mHiddenIssues : mIssues).append(issue);
        if (issue.hidden) hiddenKeys.insert(issue.projectId + "/" + issue.key);
    }
    bool keysChanged = false;
    for (int i = 0; i < unpublished.size(); ++i)
    {
        BugShareIssue issue = unpublished[i];
        if (!issue.projectId.isEmpty() && (indexOf(issue.projectId, issue.projectKey, issue.key) >= 0 || hiddenKeys.contains(issue.projectId + "/" + issue.key)))
        {
            // Somebody else published an issue with this key first
            mIssues.append(unpublished.mid(i));
            const QString key = nextKey(issue.projectId, issue.projectKey);
            mIssues = mIssues.mid(0, mIssues.size() - (unpublished.size() - i));
            for (BugShareIssue& other : unpublished)
            {
                if (other.projectId == issue.projectId && other.epicKey == issue.key && issue.isEpic()) other.epicKey = key;
            }
            issue.key = key;
            keysChanged = true;
        }
        mIssues.append(issue);
    }
    if (keysChanged) save();
}

QList<BugShareIssue> BugShareStore::unpublishedIssues() const
{
    QList<BugShareIssue> epics;
    QList<BugShareIssue> others;
    for (const BugShareIssue& issue : mIssues)
    {
        if (issue.projectId.isEmpty() || !issue.id.isEmpty()) continue;
        (issue.isEpic() ? epics : others).append(issue);
    }
    return epics + others;
}

QString BugShareStore::publishedId(const QString& projectId, const QString& key) const
{
    for (const BugShareIssue& issue : mIssues)
    {
        if (issue.projectId == projectId && issue.key == key) return issue.id;
    }
    return QString();
}

bool BugShareStore::setPublished(const BugShareIssue& issue, const QString& id, BugShareIssue& current)
{
    const int index = indexOf(issue.projectId, issue.projectKey, issue.key);
    if (index < 0) return false;
    mIssues[index].id = id;
    current = mIssues[index];
    save();
    return true;
}

bool BugShareStore::shareProject(const QString& projectKey, const QString& projectId, QString* error)
{
    for (BugShareIssue& issue : mIssues)
    {
        if (issue.projectId.isEmpty() && issue.projectKey == projectKey) issue.projectId = projectId;
    }
    if (mDeletedNumbers.contains(projectKey))
    {
        mDeletedNumbers.insert(projectId, mDeletedNumbers.take(projectKey));
        if (!saveDeletedNumbers(error)) return false;
    }
    return save(error);
}

void BugShareStore::load()
{
    for (const QJsonValue& value : BugShareFile::load(ISSUES_FILE).array())
    {
        BugShareIssue issue = BugShareIssue::fromJson(value.toObject());
        for (const QJsonValue& activity : value.toObject()[ACTIVITIES].toArray()) issue.activities.append(BugShareActivity::fromJson(activity.toObject()));
        mIssues.append(issue);
    }
    const QJsonObject numbers = BugShareFile::load(DELETED_FILE).object();
    for (auto it = numbers.begin(); it != numbers.end(); ++it) mDeletedNumbers.insert(it.key(), it.value().toInt());
}

bool BugShareStore::save(QString* error) const
{
    QJsonArray array;
    for (const BugShareIssue& issue : mIssues)
    {
        if (!issue.id.isEmpty()) continue;
        QJsonArray activities;
        for (const BugShareActivity& activity : issue.activities) activities.append(activity.toJson());
        QJsonObject object = issue.toJson();
        object[ACTIVITIES] = activities;
        array.append(object);
    }
    return BugShareFile::save(ISSUES_FILE, QJsonDocument(array), error);
}

bool BugShareStore::saveDeletedNumbers(QString* error) const
{
    QJsonObject numbers;
    for (auto it = mDeletedNumbers.begin(); it != mDeletedNumbers.end(); ++it) numbers[it.key()] = it.value();
    return BugShareFile::save(DELETED_FILE, QJsonDocument(numbers), error);
}
