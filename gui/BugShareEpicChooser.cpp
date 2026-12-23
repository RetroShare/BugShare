/*******************************************************************************
 * BugShareEpicChooser.cpp                                                     *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareEpicChooser.h"

BugShareEpicChooser::BugShareEpicChooser(QWidget* parent) : QComboBox(parent)
{
    // Long summaries must not widen the form
    setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    setMinimumContentsLength(12);
    setSizePolicy(QSizePolicy::Expanding, sizePolicy().verticalPolicy());
    setEpics({});
}

void BugShareEpicChooser::setEpics(const QList<BugShareIssue>& epics)
{
    const QString selected = epicKey();
    clear();
    addItem(tr("None"), QString());
    for (const BugShareIssue& epic : epics) addItem(QIcon(BugShareIssue::typeIconPath(epic.type)), epic.key + "  " + epic.summary, epic.key);
    setEpicKey(selected);
}

void BugShareEpicChooser::setEpicKey(const QString& key)
{
    setCurrentIndex(qMax(0, findData(key)));
}

QString BugShareEpicChooser::epicKey() const
{
    return currentData().toString();
}
