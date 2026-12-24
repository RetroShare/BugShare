/*******************************************************************************
 * BugShareUserNotify.h                                                        *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                    *
 *******************************************************************************/
#pragma once
#include "gui/common/UserNotify.h"

class BugSharePage;

// Shows the number of unread issues on the BugShare button of RetroShare
class BugShareUserNotify : public UserNotify
{
    Q_OBJECT
public:
    BugShareUserNotify(BugSharePage* page, QObject* parent);
    bool hasSetting(QString* name, QString* group) override;
private:
    QIcon getIcon() override;
    QIcon getMainIcon(bool hasNew) override;
    unsigned int getNewCount() override;
    QString getTrayMessage(bool plural) override;
    QString getNotifyMessage(bool plural) override;
    void iconClicked() override;

    BugSharePage* mPage;
};
