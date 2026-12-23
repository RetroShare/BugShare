/*******************************************************************************
 * BugSharePopup.cpp                                                           *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugSharePopup.h"
#include <QScreen>
#include <QWidget>
#include <QWindow>

void BugSharePopup::place(QWidget* popup, const QWidget* anchor)
{
    QPoint position = anchor->mapToGlobal(QPoint(0, anchor->height()));
    const QWindow* window = anchor->window()->windowHandle();
    if (const QScreen* screen = window ? window->screen() : nullptr)
    {
        const QRect available = screen->availableGeometry();
        if (position.y() + popup->height() > available.bottom()) position.setY(anchor->mapToGlobal(QPoint(0, 0)).y() - popup->height());
        position.setY(qMax(position.y(), available.top()));
        position.setX(qMax(available.left(), qMin(position.x(), available.right() - popup->width())));
    }
    popup->move(position);
}
