/*******************************************************************************
 * BugShareNoticeBar.h                                                         *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QFrame>
#include <QList>
#include "BugShareActivity.h"
class QToolButton;
class QVBoxLayout;

// The bar at the bottom of the page that says who changed what. It stays until the user closes it or opens the issues.
class BugShareNoticeBar : public QFrame
{
    Q_OBJECT
public:
    struct Notice
    {
        QString projectId;
        QString issueId;
        QString issueKey;
        BugShareActivity activity;
    };

    explicit BugShareNoticeBar(QWidget* parent = nullptr);
    // Newest first. The bar hides itself if there are none.
    void setNotices(const QList<Notice>& notices);
signals:
    void issueClicked(const QString& projectId, const QString& issueId);
    void closeRequested();
protected:
    void changeEvent(QEvent* event) override;
private:
    void showNotices();
    void updateCloseIcon();

    QList<Notice> mNotices;
    QVBoxLayout* mRows;
    QToolButton* mClose = nullptr;
};
