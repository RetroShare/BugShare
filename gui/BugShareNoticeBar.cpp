/*******************************************************************************
 * BugShareNoticeBar.cpp                                                       *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareNoticeBar.h"
#include "BugShareAvatars.h"
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
    const int MAX_ROWS = 3;
    const int AVATAR_SIZE = 16;
}

BugShareNoticeBar::BugShareNoticeBar(QWidget* parent) : QFrame(parent)
{
    setObjectName("bugshareNotice");
    // Partly transparent, so that it also suits the dark styles
    setStyleSheet("QFrame#bugshareNotice { background: rgba(46, 160, 90, 28); border: 1px solid rgba(46, 160, 90, 130); border-radius: 4px; }");
    mRows = new QVBoxLayout;
    mRows->setSpacing(4);
    mClose = new QToolButton(this);
    mClose->setAutoRaise(true);
    mClose->setToolTip(tr("Close"));
    mClose->setIconSize(QSize(12, 12));
    connect(mClose, &QToolButton::clicked, this, &BugShareNoticeBar::closeRequested);
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 6, 6, 6);
    layout->addLayout(mRows, 1);
    layout->addWidget(mClose, 0, Qt::AlignTop);
    // The nickname can be unknown when the notice arrives
    connect(BugShareAvatars::instance(), &BugShareAvatars::loaded, this, &BugShareNoticeBar::showNotices);
    updateCloseIcon();
    hide();
}

void BugShareNoticeBar::setNotices(const QList<Notice>& notices)
{
    mNotices = notices;
    showNotices();
}

void BugShareNoticeBar::showNotices()
{
    while (QLayoutItem* item = mRows->takeAt(0))
    {
        if (item->widget())
        {
            item->widget()->hide();
            item->widget()->deleteLater(); // It can be the link that was clicked
        }
        delete item;
    }
    // The usual blue can not be read in the dark styles
    const QString linkColor = palette().color(QPalette::WindowText).name();
    for (const Notice& notice : mNotices.mid(0, MAX_ROWS))
    {
        QWidget* row = new QWidget(this);
        QLabel* avatar = new QLabel(row);
        avatar->setPixmap(BugShareAvatars::instance()->icon(notice.activity.authorId).pixmap(AVATAR_SIZE, AVATAR_SIZE));
        QLabel* text = new QLabel(row);
        text->setTextFormat(Qt::RichText);
        text->setWordWrap(true);
        text->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        text->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
        text->setText("<b><a href=\"issue\" style=\"color: " + linkColor + "\">" + notice.issueKey.toHtmlEscaped() + "</a></b>&nbsp; <b>" + notice.activity.authorName().toHtmlEscaped() + "</b> "
            + notice.activity.texts().join(", ").toHtmlEscaped());
        connect(text, &QLabel::linkActivated, this, [this, notice]() { emit issueClicked(notice.projectId, notice.issueId); });
        QHBoxLayout* layout = new QHBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(avatar, 0, Qt::AlignTop);
        layout->addWidget(text, 1);
        mRows->addWidget(row);
    }
    if (mNotices.size() > MAX_ROWS) mRows->addWidget(new QLabel(tr("and %1 more").arg(mNotices.size() - MAX_ROWS), this));
    setVisible(!mNotices.isEmpty());
}

void BugShareNoticeBar::changeEvent(QEvent* event)
{
    QFrame::changeEvent(event);
    // The constructor sets the style before the button exists
    if (mClose && (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange))
    {
        updateCloseIcon();
        showNotices();
    }
}

void BugShareNoticeBar::updateCloseIcon()
{
    const int size = 48;
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(palette().color(QPalette::WindowText), 6, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(8, 8, size - 8, size - 8);
    painter.drawLine(8, size - 8, size - 8, 8);
    painter.end();
    mClose->setIcon(QIcon(pixmap));
}
