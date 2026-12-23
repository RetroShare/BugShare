/*******************************************************************************
 * BugShareAvatars.h                                                           *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QHash>
#include <QIcon>
#include <QObject>
#include <QSet>
#include <QTimer>

// Provides the avatars of GXS identities. RetroShare loads identities in the background, so
// icon() can return a generated icon first. loaded() then tells when the real one is available.
class BugShareAvatars : public QObject
{
    Q_OBJECT
public:
    static BugShareAvatars* instance();
    // An empty id gives the icon for "nobody"
    QIcon icon(const QString& id);
signals:
    void loaded(const QString& id);
private slots:
    void checkPending();
private:
    explicit BugShareAvatars(QObject* parent);
    QHash<QString, int> mPending; // Number of attempts for each identity
    QSet<QString> mUnknown;
    QTimer mTimer;
};
