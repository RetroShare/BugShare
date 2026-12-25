/*******************************************************************************
 * BugShareSettings.h                                                          *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QCoreApplication>
#include <QSettings>
#include <retroshare/rsinit.h>

namespace BugShareSettings
{
    // The settings of BugShare in the RetroShare profile. RetroShare sets no organization name,
    // and without one a plain QSettings object saves nothing on Windows.
    inline QSettings& settings()
    {
        static QSettings* settings = new QSettings(QString::fromUtf8(RsAccounts::AccountDirectory().c_str()) + "/bugshare_settings.ini", QSettings::IniFormat, QCoreApplication::instance());
        return *settings;
    }
}
