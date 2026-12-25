/*******************************************************************************
 * BugShareFile.cpp                                                            *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareFile.h"
#include <QDateTime>
#include <QFile>
#include <QObject>
#include <QSaveFile>
#include <QSet>
#include <retroshare/rsinit.h>

namespace
{
    QStringList problems;
    QSet<QString> unreadable; // Files that must not be overwritten

    QString filePath(const QString& name)
    {
        return QString::fromStdString(RsAccounts::AccountDirectory()) + "/" + name;
    }
}

QJsonDocument BugShareFile::load(const QString& name)
{
    QFile file(filePath(name));
    unreadable.remove(name);
    if (!file.exists()) return QJsonDocument();
    if (file.open(QIODevice::ReadOnly))
    {
        const QByteArray data = file.readAll();
        const bool complete = file.error() == QFileDevice::NoError;
        file.close();
        const QJsonDocument document = QJsonDocument::fromJson(data);
        if (complete && !document.isNull()) return document;
        const QString copy = name + ".damaged-" + QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss");
        if (complete && QFile::rename(filePath(name), filePath(copy)))
        {
            problems.append(QObject::tr("%1 is damaged and could not be read. BugShare kept it as %2 in your RetroShare profile.").arg(name, copy));
            return QJsonDocument();
        }
    }
    unreadable.insert(name);
    problems.append(QObject::tr("%1 could not be read. BugShare does not change this file, so your changes can not be saved until RetroShare is started again.").arg(name));
    return QJsonDocument();
}

bool BugShareFile::save(const QString& name, const QJsonDocument& document, QString* error)
{
    QSaveFile file(filePath(name));
    if (!unreadable.contains(name) && file.open(QIODevice::WriteOnly) && file.write(document.toJson(QJsonDocument::Indented)) >= 0 && file.commit()) return true;
    if (error) *error = QObject::tr("Could not save BugShare data to the RetroShare profile.");
    return false;
}

QStringList BugShareFile::takeProblems()
{
    const QStringList result = problems;
    problems.clear();
    return result;
}
