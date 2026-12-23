/*******************************************************************************
 * BugShareEpicChooser.h                                                       *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QComboBox>
#include <QList>
#include "BugShareIssue.h"

// Lets the user pick the epic an issue belongs to, with "None" as the default
class BugShareEpicChooser : public QComboBox
{
    Q_OBJECT
public:
    explicit BugShareEpicChooser(QWidget* parent = nullptr);
    void setEpics(const QList<BugShareIssue>& epics);
    // Selects "None" if there is no such epic
    void setEpicKey(const QString& key);
    QString epicKey() const;
};
