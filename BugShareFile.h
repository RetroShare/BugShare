/*******************************************************************************
 * BugShareFile.h                                                              *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QJsonDocument>
#include <QString>
#include <QStringList>

// JSON files of BugShare in the RetroShare profile. A file that can not be read is never overwritten.
namespace BugShareFile
{
    // Returns a null document if there is no file. A damaged file gets another name, so that it can still be repaired.
    QJsonDocument load(const QString& name);
    bool save(const QString& name, const QJsonDocument& document, QString* error = nullptr);
    // What the user has to know about the files that load() could not read. Every problem is returned once.
    QStringList takeProblems();
}
