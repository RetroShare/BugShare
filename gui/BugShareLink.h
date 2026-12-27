/*******************************************************************************
 * BugShareLink.h                                                              *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QObject>
#include <QVariantList>
class BugSharePage;

// The connection to other plugins, described in docs/PluginLink.md of RetroGit.
// They find this object by its name "BugShareLink" among the children of the application and call it by name,
// so that no plugin needs the headers or the library of the other.
// Never change an existing function. Add a new one and increase linkVersion().
class BugShareLink : public QObject
{
    Q_OBJECT
public:
    explicit BugShareLink(BugSharePage* page);
    Q_INVOKABLE int linkVersion() const { return 1; }
    // Issues that the text mentions, in the projects that belong to the RetroGit repository: maps with key, summary and status
    Q_INVOKABLE QVariantList issuesIn(const QString& repositoryId, const QString& text) const;
    // Shows BugShare with the issue. Returns false if there is no such issue.
    Q_INVOKABLE bool openIssue(const QString& repositoryId, const QString& key);
private:
    BugSharePage* mPage;
};
