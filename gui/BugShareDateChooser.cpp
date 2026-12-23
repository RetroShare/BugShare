/*******************************************************************************
 * BugShareDateChooser.cpp                                                     *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareDateChooser.h"
#include "BugSharePopup.h"
#include <QCalendarWidget>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

BugShareDateChooser::BugShareDateChooser(QWidget* parent) : QComboBox(parent)
{
    addItem(QString());
    setDate(QDate());
}

void BugShareDateChooser::setDate(const QDate& date)
{
    const bool changed = date != mDate;
    mDate = date;
    setItemText(0, date.isValid() ? QLocale().toString(date, "d MMM yyyy") : tr("Not set"));
    if (changed) emit dateChanged();
}

QDate BugShareDateChooser::date() const
{
    return mDate;
}

void BugShareDateChooser::createPopup()
{
    mPopup = new QFrame(this, Qt::Popup);
    mPopup->setFrameShape(QFrame::StyledPanel);
    // Clicking the chooser again closes the popup instead of opening it anew
    mPopup->setAttribute(Qt::WA_NoMouseReplay);
    mPopup->installEventFilter(this);
    mCalendar = new QCalendarWidget(mPopup);
    mCalendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    QPushButton* todayButton = new QPushButton(tr("Today"), mPopup);
    QPushButton* clearButton = new QPushButton(tr("Clear"), mPopup);
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(todayButton);
    buttons->addStretch();
    buttons->addWidget(clearButton);
    QVBoxLayout* layout = new QVBoxLayout(mPopup);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);
    layout->addWidget(mCalendar);
    layout->addLayout(buttons);
    connect(mCalendar, &QCalendarWidget::clicked, this, &BugShareDateChooser::choose);
    connect(mCalendar, &QCalendarWidget::activated, this, &BugShareDateChooser::choose);
    connect(todayButton, &QPushButton::clicked, this, [this]() { choose(QDate::currentDate()); });
    connect(clearButton, &QPushButton::clicked, this, [this]() { choose(QDate()); });
}

void BugShareDateChooser::showPopup()
{
    if (!mPopup) createPopup();
    mCalendar->setSelectedDate(mDate.isValid() ? mDate : QDate::currentDate());
    mCalendar->showSelectedDate();
    mPopup->resize(mPopup->sizeHint());
    BugSharePopup::place(mPopup, this);
    mPopup->show();
    mCalendar->setFocus(Qt::PopupFocusReason);
}

void BugShareDateChooser::hidePopup()
{
    if (mPopup) mPopup->hide();
    QComboBox::hidePopup();
}

void BugShareDateChooser::choose(const QDate& date)
{
    hidePopup();
    setDate(date);
}

bool BugShareDateChooser::eventFilter(QObject* object, QEvent* event)
{
    if (object == mPopup && event->type() == QEvent::KeyPress && static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape)
    {
        hidePopup();
        return true;
    }
    return QComboBox::eventFilter(object, event);
}
