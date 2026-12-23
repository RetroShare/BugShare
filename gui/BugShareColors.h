/*******************************************************************************
 * BugShareColors.h                                                            *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QColor>
#include <QPalette>

namespace BugShareColors
{
    // A color between the background (0) and the text (100), so that it also suits the dark styles
    inline QColor mix(const QPalette& palette, int textPercent)
    {
        const QColor base = palette.color(QPalette::Base);
        const QColor text = palette.color(QPalette::Text);
        const auto channel = [textPercent](int from, int to) { return from + (to - from) * textPercent / 100; };
        return QColor(channel(base.red(), text.red()), channel(base.green(), text.green()), channel(base.blue(), text.blue()));
    }
}
