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
#include <QList>

class BugShareStore
{
public:
    BugShareStore();
    QList<BugShareIssue> all() const;
    bool find(const QString& key, BugShareIssue& issue) const;
    bool add(BugShareIssue issue, QString* error = nullptr);
    bool update(const BugShareIssue& issue, QString* error = nullptr);
    bool remove(const QString& key, QString* error = nullptr);
    QString nextKey(const QString& projectKey) const;
private:
    void load();
    bool save(QString* error = nullptr) const;
    QList<BugShareIssue> mIssues;
};
