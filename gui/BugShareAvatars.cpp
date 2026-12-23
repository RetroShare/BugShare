/*******************************************************************************
 * BugShareAvatars.cpp                                                         *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareAvatars.h"
#include <QCoreApplication>
#include <QStringList>
#include <gui/gxs/GxsIdDetails.h>
#include <retroshare/rsidentity.h>

namespace
{
    const int RETRY_INTERVAL = 300; // ms
    const int MAX_ATTEMPTS = 20;
}

BugShareAvatars* BugShareAvatars::instance()
{
    static BugShareAvatars* avatars = new BugShareAvatars(QCoreApplication::instance());
    return avatars;
}

BugShareAvatars::BugShareAvatars(QObject* parent) : QObject(parent)
{
    mTimer.setInterval(RETRY_INTERVAL);
    connect(&mTimer, &QTimer::timeout, this, &BugShareAvatars::checkPending);
}

QIcon BugShareAvatars::icon(const QString& id)
{
    const RsGxsId gxsId = id.isEmpty() ? RsGxsId() : RsGxsId(id.toStdString());
    if (gxsId.isNull()) return QIcon(":/bugshare/gui/images/unassigned.png");

    RsIdentityDetails details;
    if (rsIdentity && rsIdentity->getIdDetails(gxsId, details))
    {
        QList<QIcon> icons;
        GxsIdDetails::getIcons(details, icons, GxsIdDetails::ICON_TYPE_AVATAR);
        if (!icons.isEmpty()) return icons.first();
    }
    else if (!mPending.contains(id) && !mUnknown.contains(id))
    {
        mPending.insert(id, 0);
        mTimer.start();
    }
    return QIcon(GxsIdDetails::makeDefaultIcon(gxsId));
}

void BugShareAvatars::checkPending()
{
    QStringList found;
    for (auto it = mPending.begin(); it != mPending.end();)
    {
        RsIdentityDetails details;
        if (rsIdentity && rsIdentity->getIdDetails(RsGxsId(it.key().toStdString()), details))
        {
            found.append(it.key());
            it = mPending.erase(it);
        }
        else if (++it.value() >= MAX_ATTEMPTS)
        {
            mUnknown.insert(it.key());
            it = mPending.erase(it);
        }
        else
        {
            ++it;
        }
    }
    if (mPending.isEmpty()) mTimer.stop();
    for (const QString& id : found) emit loaded(id);
}
