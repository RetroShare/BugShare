/*******************************************************************************
 * BugSharePopup.h                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
class QWidget;

namespace BugSharePopup
{
    // Moves a popup below its anchor, or above it if there is no room on the screen
    void place(QWidget* popup, const QWidget* anchor);
}
