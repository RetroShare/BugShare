/*******************************************************************************
 * BugShareRepositories.cpp                                                    *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareRepositories.h"
#include "BugShareSettings.h"
#include <QCoreApplication>
#include <QRegularExpression>

namespace
{
    QString requestName(const QString& repositoryId, const QString& projectKey)
    {
        return repositoryId + "/" + projectKey;
    }

    // Shared projects are known by their group, the others by their key
    QString unsharedSettingName(const rsbugshare::BugShareProject& project)
    {
        return "bugshare/repositories/key-" + QString::fromStdString(project.key);
    }

    QString settingName(const rsbugshare::BugShareProject& project)
    {
        return project.groupId.isNull() ? unsharedSettingName(project) : "bugshare/repositories/" + QString::fromStdString(project.groupId.toStdString());
    }

    // "Bug Share" and "bug-share" are the same name
    QString comparableName(const QString& name)
    {
        QString result;
        for (const QChar& character : name)
        {
            if (character.isLetterOrNumber()) result += character.toCaseFolded();
        }
        return result;
    }
}

const char* const BugShareRepositories::NO_REPOSITORY = "none";

BugShareRepositories::BugShareRepositories(QObject* parent) : QObject(parent)
{
}

bool BugShareRepositories::isAvailable()
{
    if (mRetroGit) return true;
    QObject* link = QCoreApplication::instance()->findChild<QObject*>("RetroGitLink", Qt::FindDirectChildrenOnly);
    int version = 0;
    if (!link || !QMetaObject::invokeMethod(link, "linkVersion", Qt::DirectConnection, Q_RETURN_ARG(int, version)) || version < 1) return false;
    mRetroGit = link;
    // By name, because BugShare does not know the class
    connect(link, SIGNAL(repositoriesReady(QVariantMap)), this, SLOT(showRepositories(QVariantMap)));
    connect(link, SIGNAL(commitsReady(QString,QString,QVariantMap)), this, SLOT(showCommits(QString,QString,QVariantMap)));
    connect(link, SIGNAL(changed()), this, SLOT(updateAll()));
    QMetaObject::invokeMethod(link, "requestRepositories", Qt::DirectConnection);
    return true;
}

bool BugShareRepositories::isFound() const
{
    return !mRetroGit.isNull();
}

void BugShareRepositories::update()
{
    const bool known = !mRetroGit.isNull();
    if (isAvailable() && known) updateAll(); // Otherwise the repositories were just requested
}

void BugShareRepositories::updateAll()
{
    if (!mRetroGit) return;
    QMetaObject::invokeMethod(mRetroGit, "requestRepositories", Qt::DirectConnection);
    for (Request& request : mRequests) requestCommits(request);
}

QList<BugShareRepositories::Repository> BugShareRepositories::repositories() const
{
    return mRepositories;
}

bool BugShareRepositories::isLoaded() const
{
    return mLoaded;
}

bool BugShareRepositories::isOwner(const rsbugshare::BugShareProject& project)
{
    return project.own || project.groupId.isNull();
}

bool BugShareRepositories::hasSharedRepository(const rsbugshare::BugShareProject& project)
{
    return !project.groupId.isNull() && !project.repositoryId.empty() && project.repositoryId != NO_REPOSITORY;
}

QString BugShareRepositories::choice(const rsbugshare::BugShareProject& project) const
{
    if (isOwner(project) && !project.repositoryId.empty()) return QString::fromStdString(project.repositoryId);
    const QSettings& settings = BugShareSettings::settings();
    const QString name = settingName(project);
    if (!isOwner(project))
    {
        // Only the owner can choose no repository. Earlier versions offered it to everybody.
        const QString local = settings.value(name).toString();
        return local == NO_REPOSITORY ? QString() : local;
    }
    if (settings.contains(name) || !project.own) return settings.value(name).toString();
    // Chosen before the project was shared
    return settings.value(unsharedSettingName(project)).toString();
}

void BugShareRepositories::setLocalChoice(const rsbugshare::BugShareProject& project, const QString& choice)
{
    BugShareSettings::settings().setValue(settingName(project), choice);
    emit changed();
}

void BugShareRepositories::removeLocalChoice(const rsbugshare::BugShareProject& project)
{
    BugShareSettings::settings().remove(settingName(project));
    if (project.own) BugShareSettings::settings().remove(unsharedSettingName(project));
    emit changed();
}

QString BugShareRepositories::foundRepository(const rsbugshare::BugShareProject& project) const
{
    const QString name = comparableName(QString::fromStdString(project.name));
    if (name.isEmpty()) return QString();
    const QString ownerId = project.ownerId.isNull() ? QString() : QString::fromStdString(project.ownerId.toStdString());
    QStringList sameOwner;
    QStringList own;
    for (const Repository& repository : mRepositories)
    {
        if (comparableName(repository.name) != name) continue;
        // Anybody can use the name of the project, so a repository of others counts only with the same owner
        if (!ownerId.isEmpty() && repository.ownerId == ownerId) sameOwner.append(repository.id);
        else if (repository.own) own.append(repository.id);
    }
    const QStringList& found = sameOwner.isEmpty() ? own : sameOwner;
    return found.size() == 1 ? found.first() : QString();
}

QString BugShareRepositories::repositoryOf(const rsbugshare::BugShareProject& project) const
{
    QString chosen = choice(project);
    if (chosen.isEmpty()) chosen = QString::fromStdString(project.repositoryId);
    if (chosen.isEmpty()) return foundRepository(project);
    for (const Repository& repository : mRepositories)
    {
        if (repository.id == chosen) return chosen;
    }
    return QString(); // None, or not subscribed
}

QString BugShareRepositories::nameOf(const QString& repositoryId) const
{
    for (const Repository& repository : mRepositories)
    {
        if (repository.id == repositoryId) return repository.name;
    }
    return QString();
}

BugShareRepositories::Commits BugShareRepositories::commits(const QString& repositoryId, const QString& projectKey)
{
    if (repositoryId.isEmpty() || !mRetroGit) return Commits();
    const QString name = requestName(repositoryId, projectKey);
    if (!mRequests.contains(name))
    {
        Request& request = mRequests[name];
        request.repositoryId = repositoryId;
        request.projectKey = projectKey;
        requestCommits(request);
    }
    return mRequests[name].commits;
}

void BugShareRepositories::requestCommits(Request& request)
{
    request.again = request.running;
    if (request.running) return;
    // The answer comes later, never during this call
    request.running = QMetaObject::invokeMethod(mRetroGit, "requestCommits", Qt::DirectConnection, Q_ARG(QString, request.repositoryId), Q_ARG(QString, request.projectKey));
}

void BugShareRepositories::open(const QString& repositoryId, const QString& hash)
{
    if (mRetroGit && !repositoryId.isEmpty()) QMetaObject::invokeMethod(mRetroGit, "openRepository", Qt::DirectConnection, Q_ARG(QString, repositoryId), Q_ARG(QString, hash));
}

void BugShareRepositories::showRepositories(const QVariantMap& result)
{
    if (!result["ok"].toBool()) return;
    mLoaded = true;
    mRepositories.clear();
    for (const QVariant& value : result["repositories"].toList())
    {
        const QVariantMap map = value.toMap();
        Repository repository;
        repository.id = map["id"].toString();
        repository.name = map["name"].toString();
        repository.ownerId = map["ownerId"].toString();
        repository.own = map["own"].toBool();
        mRepositories.append(repository);
    }
    emit changed();
}

void BugShareRepositories::showCommits(const QString& repositoryId, const QString& projectKey, const QVariantMap& result)
{
    const auto request = mRequests.find(requestName(repositoryId, projectKey));
    if (request == mRequests.end()) return;
    request->running = false;
    if (request->again) requestCommits(*request);
    request->commits = Commits();
    request->commits.loaded = true;
    request->commits.readable = result["ok"].toBool();
    for (const QVariant& value : result["commits"].toList())
    {
        const QVariantMap map = value.toMap();
        Commit commit;
        commit.hash = map["hash"].toString();
        commit.title = map["title"].toString();
        commit.author = map["author"].toString();
        commit.time = QDateTime::fromSecsSinceEpoch(map["time"].toLongLong());
        commit.issues = map["issues"].toStringList();
        commit.parents = map["parents"].toStringList();
        request->commits.list.append(commit);
    }
    emit changed();
}

QStringList BugShareRepositories::keysIn(const QString& text, const QString& projectKey)
{
    QStringList keys;
    if (projectKey.isEmpty()) return keys;
    // The addition is that of an issue whose number was used twice
    const QRegularExpression format("(?<![A-Za-z0-9])" + QRegularExpression::escape(projectKey) + "-[1-9][0-9]*(?:-[0-9a-f]{6})?(?![A-Za-z0-9])");
    QRegularExpressionMatchIterator matches = format.globalMatch(text);
    while (matches.hasNext()) keys.append(matches.next().captured());
    keys.removeDuplicates();
    return keys;
}

QString BugShareRepositories::knownKey(const QString& written, const QStringList& known)
{
    if (known.contains(written)) return written;
    // The end can be a word of the text, as in BUG-5-decade
    const QString shorter = written.section('-', 0, -2);
    return known.contains(shorter) ? shorter : QString();
}
