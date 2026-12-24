/*******************************************************************************
 * BugShareUserNotify.cpp                                                      *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                    *
 *******************************************************************************/
#include "BugShareUserNotify.h"
#include "BugSharePage.h"
#include "gui/MainWindow.h"

BugShareUserNotify::BugShareUserNotify(BugSharePage* page, QObject* parent) : UserNotify(parent), mPage(page)
{
    connect(page, &BugSharePage::unreadChanged, this, &BugShareUserNotify::updateIcon);
}

// RetroShare offers a tray icon for BugShare in its settings
bool BugShareUserNotify::hasSetting(QString* name, QString* group)
{
    if (name) *name = tr("BugShare issue");
    if (group) *group = "BugShare";
    return true;
}

QIcon BugShareUserNotify::getIcon()
{
    return QIcon(":/bugshare/gui/images/bugshare-logo.png");
}

QIcon BugShareUserNotify::getMainIcon(bool hasNew)
{
    return hasNew ? QIcon(":/bugshare/gui/images/bugshare-notify.png") : getIcon();
}

unsigned int BugShareUserNotify::getNewCount()
{
    return mPage->unreadCount();
}

QString BugShareUserNotify::getTrayMessage(bool plural)
{
    return plural ? tr("You have %1 new or changed issues") : tr("You have %1 new or changed issue");
}

QString BugShareUserNotify::getNotifyMessage(bool plural)
{
    return plural ? tr("%1 new or changed issues") : tr("%1 new or changed issue");
}

void BugShareUserNotify::iconClicked()
{
    MainWindow::showWindow(mPage);
}
