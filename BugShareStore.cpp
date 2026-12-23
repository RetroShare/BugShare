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
#include <QDateTime>
#include <QFile>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QObject>
#include <retroshare/rsinit.h>

namespace
{
    bool isValid(const BugShareIssue& issue, QString* error)
    {
        QString problem;
        if (issue.summary.trimmed().isEmpty()) problem = QObject::tr("Summary is required.");
        else if (issue.startDate.isValid() && issue.dueDate.isValid() && issue.dueDate < issue.startDate) problem = QObject::tr("The due date is before the start date.");
        if (error && !problem.isEmpty()) *error = problem;
        return problem.isEmpty();
    }
}

BugShareStore::BugShareStore()
{
    load();
}

QList<BugShareIssue> BugShareStore::all() const
{
    return mIssues;
}

bool BugShareStore::find(const QString& key, BugShareIssue& issue) const
{
    for (const BugShareIssue& candidate : mIssues)
    {
        if (candidate.key == key)
        {
            issue = candidate;
            return true;
        }
    }
    return false;
}

QString BugShareStore::nextKey(const QString& projectKey) const
{
    const QString prefix = projectKey + "-";
    int number = 0;
    for (const BugShareIssue& issue : mIssues)
    {
        if (!issue.key.startsWith(prefix)) continue;
        bool ok = false;
        const int value = issue.key.mid(prefix.size()).toInt(&ok);
        if (ok && value > number)
        {
            number = value;
        }
    }
    return prefix + QString::number(number + 1);
}

bool BugShareStore::add(BugShareIssue issue, QString* error)
{
    if (!isValid(issue, error)) return false;
    issue.key = nextKey(issue.projectKey);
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
    if (!isValid(issue, error)) return false;
    for (int i = 0; i < mIssues.size(); ++i)
    {
        if (mIssues[i].key == issue.key)
        {
            const QList<BugShareIssue> previous = mIssues;
            BugShareIssue replacement = issue;
            replacement.updated = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
            mIssues[i] = replacement;
            if (save(error)) return true;
            mIssues = previous;
            return false;
        }
    }
    if (error) *error = QObject::tr("The selected issue no longer exists.");
    return false;
}

bool BugShareStore::remove(const QString& key, QString* error)
{
    for (int i = 0; i < mIssues.size(); ++i)
    {
        if (mIssues[i].key == key)
        {
            const QList<BugShareIssue> previous = mIssues;
            mIssues.removeAt(i);
            // The key can be used again, so issues of a deleted epic must not keep it
            for (BugShareIssue& issue : mIssues)
            {
                if (issue.epicKey == key) issue.epicKey.clear();
            }
            if (save(error)) return true;
            mIssues = previous;
            return false;
        }
    }
    if (error) *error = QObject::tr("The selected issue no longer exists.");
    return false;
}

void BugShareStore::load()
{
    QFile file(QString::fromStdString(RsAccounts::AccountDirectory() + "/bugshare_issues.json"));
    if (!file.open(QIODevice::ReadOnly)) return;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    for (const QJsonValue& value : document.array())
    {
        mIssues.append(BugShareIssue::fromJson(value.toObject()));
    }
}

bool BugShareStore::save(QString* error) const
{
    QJsonArray array;
    for (const BugShareIssue& issue : mIssues)
    {
        array.append(issue.toJson());
    }
    const QString path = QString::fromStdString(RsAccounts::AccountDirectory() + "/bugshare_issues.json");
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(array).toJson(QJsonDocument::Indented)) < 0 || !file.commit())
    {
        if (error) *error = QObject::tr("Could not save BugShare data to the RetroShare profile.");
        return false;
    }
    return true;
}
