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

BugShareStore::BugShareStore()
{
    load();
}

QList<BugShareIssue> BugShareStore::all() const
{
    return mIssues;
}

QString BugShareStore::nextKey() const
{
    int number = 0;
    for (const BugShareIssue& issue : mIssues)
    {
        bool ok = false;
        const int value = issue.key.section('-', 1, 1).toInt(&ok);
        if (ok && value > number)
        {
            number = value;
        }
    }
    return QString("BUGSHARE-%1").arg(number + 1, 4, 10, QChar('0'));
}

bool BugShareStore::add(BugShareIssue issue, QString* error)
{
    if (issue.summary.trimmed().isEmpty())
    {
        if (error) *error = QObject::tr("Summary is required.");
        return false;
    }
    issue.key = nextKey();
    issue.created = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    issue.updated = issue.created;
    mIssues.append(issue);
    return save(error);
}

bool BugShareStore::update(const BugShareIssue& issue, QString* error)
{
    for (int i = 0; i < mIssues.size(); ++i)
    {
        if (mIssues[i].key == issue.key)
        {
            BugShareIssue replacement = issue;
            replacement.updated = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
            mIssues[i] = replacement;
            return save(error);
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
            mIssues.removeAt(i);
            return save(error);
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
