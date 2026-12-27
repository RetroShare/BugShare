/*******************************************************************************
 * BugShareRepositories.h                                                      *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantMap>
#include "interface/rsBugShare.h"

// The repositories and commits of the RetroGit plugin, if it is installed.
// RetroGit is called only by name, see docs/PluginLink.md of RetroGit.
class BugShareRepositories : public QObject
{
    Q_OBJECT
public:
    struct Repository
    {
        QString id;
        QString name;
        QString ownerId;
        bool own = false;
    };
    struct Commit
    {
        QString hash;
        QString title;
        QString author;
        QDateTime time;
        QStringList issues; // Keys as they are written in the message
        QStringList parents; // Hashes, always empty with the first version of the link
    };
    struct Commits
    {
        bool loaded = false;
        bool readable = false; // False if RetroGit has not downloaded the repository
        QList<Commit> list;    // Newest first, and every commit before its parents
    };

    explicit BugShareRepositories(QObject* parent = nullptr);
    // RetroGit can be loaded after BugShare, so this looks for it until it is there
    bool isAvailable();
    // What isAvailable() has found the last time
    bool isFound() const;
    // Asks RetroGit for the repositories and for the commits that were used before
    void update();
    QList<Repository> repositories() const;
    // False until RetroGit has answered for the first time
    bool isLoaded() const;

    // The owner chooses the repository for everybody, and it is part of the project
    static bool isOwner(const rsbugshare::BugShareProject& project);
    // The project tells everybody which repository belongs to it
    static bool hasSharedRepository(const rsbugshare::BugShareProject& project);
    // The choice of the user for a project: the ID of a repository, NO_REPOSITORY (only the owner), or empty to use
    // the repository of the project, or the one with its name if the project has none
    static const char* const NO_REPOSITORY;
    QString choice(const rsbugshare::BugShareProject& project) const;
    // A choice that is only for this user
    void setLocalChoice(const rsbugshare::BugShareProject& project, const QString& choice);
    void removeLocalChoice(const rsbugshare::BugShareProject& project);
    // The repository with the name of the project that has the same owner or belongs to the user, or an empty ID
    QString foundRepository(const rsbugshare::BugShareProject& project) const;
    // The repository to use, or an empty ID if there is none or RetroGit does not have it
    QString repositoryOf(const rsbugshare::BugShareProject& project) const;

    QString nameOf(const QString& repositoryId) const;

    // What is known now. The first call for a project asks RetroGit, and changed() follows.
    Commits commits(const QString& repositoryId, const QString& projectKey);
    // Shows the repository in RetroGit, and one of its commits if there is a hash
    void open(const QString& repositoryId, const QString& hash = QString());

    // Keys of issues in a text, such as BUG-5
    static QStringList keysIn(const QString& text, const QString& projectKey);
    // The issue that a written key belongs to, or an empty text if it is not one of the known ones
    static QString knownKey(const QString& written, const QStringList& known);
signals:
    void changed();
private slots:
    void showRepositories(const QVariantMap& result);
    void showCommits(const QString& repositoryId, const QString& projectKey, const QVariantMap& result);
    void updateAll();
private:
    struct Request
    {
        QString repositoryId;
        QString projectKey;
        Commits commits;
        bool running = false;
        bool again = false; // Something changed while the request was running
    };
    void requestCommits(Request& request);

    QPointer<QObject> mRetroGit;
    QList<Repository> mRepositories;
    bool mLoaded = false;
    QHash<QString, Request> mRequests; // By repository and project key
};
