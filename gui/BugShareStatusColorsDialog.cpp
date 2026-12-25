/*******************************************************************************
 * BugShareStatusColorsDialog.cpp                                              *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareStatusColorsDialog.h"
#include "BugShareIndicators.h"
#include "BugShareIssue.h"
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

BugShareStatusColorsDialog::BugShareStatusColorsDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Status colors"));
    ensurePolished(); // The style can change the palette
    QVBoxLayout* layout = new QVBoxLayout(this);
    QLabel* info = new QLabel(tr("Click a color to change it. The colors are only used on this computer."), this);
    info->setWordWrap(true);
    layout->addWidget(info);

    QFormLayout* form = new QFormLayout;
    for (const QString& status : BugShareIssue::statuses())
    {
        QPushButton* button = new QPushButton(this);
        button->setIconSize(QSize(120, 18));
        button->setAutoDefault(false);
        button->setAccessibleName(BugShareIssue::displayName(status));
        connect(button, &QPushButton::clicked, this, [this, status]()
        {
            const QColor color = QColorDialog::getColor(mColors.value(status), this, tr("Color of %1").arg(BugShareIssue::displayName(status)));
            if (color.isValid()) setColor(status, color);
        });
        mButtons.insert(status, button);
        setColor(status, BugShareIndicators::statusColor(status, palette()));
        form->addRow(BugShareIssue::displayName(status), button);
    }
    layout->addLayout(form);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    QPushButton* defaults = buttons->addButton(tr("Default colors"), QDialogButtonBox::ResetRole);
    connect(defaults, &QPushButton::clicked, this, [this]()
    {
        for (const QString& status : BugShareIssue::statuses()) setColor(status, BugShareIndicators::defaultStatusColor(status, palette()));
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void BugShareStatusColorsDialog::accept()
{
    for (auto it = mColors.constBegin(); it != mColors.constEnd(); ++it) BugShareIndicators::setStatusColor(it.key(), it.value());
    QDialog::accept();
}

void BugShareStatusColorsDialog::setColor(const QString& status, const QColor& color)
{
    mColors.insert(status, color);
    QPushButton* button = mButtons.value(status);
    QPixmap pixmap(button->iconSize());
    pixmap.fill(color);
    QPainter painter(&pixmap);
    painter.setPen(QColor(127, 127, 127));
    painter.drawRect(pixmap.rect().adjusted(0, 0, -1, -1));
    // Shows how the text of the tag will look
    QFont font = button->font();
    font.setBold(true);
    font.setPixelSize(11);
    painter.setFont(font);
    painter.setPen(BugShareIndicators::statusTextColor(color));
    painter.drawText(pixmap.rect(), Qt::AlignCenter, BugShareIssue::displayName(status).toUpper());
    painter.end();
    button->setIcon(QIcon(pixmap));
    button->setToolTip(color.name());
}
