/*******************************************************************************
 * BugShareStatusColorsDialog.h                                                *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QColor>
#include <QDialog>
#include <QHash>
#include <QString>

class QPushButton;

// Lets the user choose the color of every status
class BugShareStatusColorsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit BugShareStatusColorsDialog(QWidget* parent = nullptr);
    void accept() override;
private:
    void setColor(const QString& status, const QColor& color);
    QHash<QString, QPushButton*> mButtons;
    QHash<QString, QColor> mColors;
};
