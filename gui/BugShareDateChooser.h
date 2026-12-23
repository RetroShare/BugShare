/*******************************************************************************
 * BugShareDateChooser.h                                                       *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QComboBox>
#include <QDate>

class QCalendarWidget;
class QFrame;

// Lets the user pick a date from a calendar. No date is set by default.
// QDateEdit is not used here because it always has a date.
class BugShareDateChooser : public QComboBox
{
    Q_OBJECT
public:
    explicit BugShareDateChooser(QWidget* parent = nullptr);
    void setDate(const QDate& date);
    QDate date() const;
    void showPopup() override;
    void hidePopup() override;
signals:
    void dateChanged();
protected:
    bool eventFilter(QObject* object, QEvent* event) override;
private:
    void createPopup();
    void choose(const QDate& date);
    QDate mDate;
    QFrame* mPopup = nullptr;
    QCalendarWidget* mCalendar = nullptr;
};
