/*******************************************************************************
 * BugShareStore.h                                                             *
 *                                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify        *
 * it under the terms of the GNU Affero General Public License as published    *
 * by the Free Software Foundation, either version 3 of the License, or        *
 * (at your option) any later version.                                         *
 *******************************************************************************/
#pragma once

#include "BugShareIssue.h"
#include <QHash>
#include <QList>

// Issues of all projects. Issues that are not published are saved in the RetroShare profile,
// the others are kept by GXS and only held in memory here.
class BugShareStore
{
public:
    BugShareStore();

    // Project that the functions below work on. The ID is empty if it is not shared.
    void setProject(const QString& projectId, const QString& projectKey);
    QList<BugShareIssue> all() const;
    // Issues of any project
    QList<BugShareIssue> all(const QString& projectId, const QString& projectKey) const;
    bool find(const QString& key, BugShareIssue& issue) const;
    bool findId(const QString& id, BugShareIssue& issue) const;
    // The current version of an issue of any project
    bool findCurrent(const BugShareIssue& version, BugShareIssue& issue) const;
    bool add(BugShareIssue issue, QString* error = nullptr);
    bool update(const BugShareIssue& issue, QString* error = nullptr);
    bool remove(const BugShareIssue& issue, QString* error = nullptr);

    // Issues of any project, and the highest number used in every shared project, by project ID
    void setPublishedIssues(const QList<BugShareIssue>& issues, const QHash<QString, int>& lastNumbers);
    // Issues of shared projects that still have to be published, epics first
    QList<BugShareIssue> unpublishedIssues() const;
    QString publishedId(const QString& projectId, const QString& key) const;
    // Sets the ID of an issue after it was published. Returns false if it was deleted meanwhile.
    bool setPublished(const BugShareIssue& issue, const QString& id, BugShareIssue& current);
    // Moves the issues of a project that was only on this computer to a shared project
    bool shareProject(const QString& projectKey, const QString& projectId, QString* error = nullptr);
private:
    int indexOf(const QString& projectId, const QString& projectKey, const QString& key) const;
    QString nextKey(const QString& projectId, const QString& projectKey) const;
    bool keepNumber(const BugShareIssue& issue, QString* error);
    void load();
    bool save(QString* error = nullptr) const;
    bool saveDeletedNumbers(QString* error = nullptr) const;
    QList<BugShareIssue> mIssues;
    QHash<QString, int> mDeletedNumbers;   // Highest number of the deleted issues that were not published, by project ID, or by key if the project is not shared
    QHash<QString, int> mPublishedNumbers; // Highest number of the published issues, with the deleted ones, by project ID
    QString mProjectId;
    QString mProjectKey;
};
