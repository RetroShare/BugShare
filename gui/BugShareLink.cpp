/*******************************************************************************
 * BugShareLink.cpp                                                            *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareLink.h"
#include "BugSharePage.h"
#include <QApplication>

BugShareLink::BugShareLink(BugSharePage* page) : QObject(qApp), mPage(page)
{
    setObjectName("BugShareLink");
}

QVariantList BugShareLink::issuesIn(const QString& repositoryId, const QString& text) const
{
    return mPage->issuesIn(repositoryId, text);
}

bool BugShareLink::openIssue(const QString& repositoryId, const QString& key)
{
    return mPage->openIssueOf(repositoryId, key);
}
