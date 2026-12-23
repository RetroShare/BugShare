/*******************************************************************************
 * BugShareAssigneeChooser.cpp                                                 *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareAssigneeChooser.h"
#include "BugShareAvatars.h"
#include <QCoreApplication>
#include <QFrame>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QScreen>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWindow>
#include <algorithm>
#include <retroshare/rsidentity.h>
#include <util/qtthreadsutils.h>
#include <util/rsthreads.h>

namespace
{
    const int ROLE_ID = Qt::UserRole;
    const int ROLE_NAME = Qt::UserRole + 1;
    const int ROLE_INDEX = Qt::UserRole; // Position in the combo box, for the rows of the popup
    const int POPUP_ROWS = 10;
    const QSize AVATAR_SIZE(20, 20);
}

BugShareAssigneeChooser::BugShareAssigneeChooser(QWidget* parent) : QComboBox(parent)
{
    setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    setMinimumContentsLength(12);
    setIconSize(AVATAR_SIZE);
    connect(BugShareAvatars::instance(), &BugShareAvatars::loaded, this, &BugShareAssigneeChooser::updateAvatar);
    rebuild(QString(), QString());
    reload();
}

void BugShareAssigneeChooser::setAssignee(const QString& id, const QString& name)
{
    rebuild(id, name);
}

QString BugShareAssigneeChooser::assigneeId() const
{
    return currentData(ROLE_ID).toString();
}

QString BugShareAssigneeChooser::assigneeName() const
{
    return currentData(ROLE_NAME).toString();
}

void BugShareAssigneeChooser::reload()
{
    if (!rsIdentity) return;
    // The chooser can be gone when the answer arrives, so only the GUI thread looks at it
    const QPointer<BugShareAssigneeChooser> chooser(this);
    RsThread::async([chooser]()
    {
        std::list<RsGroupMetaData> summaries;
        if (!rsIdentity->getIdentitiesSummaries(summaries)) return;
        QList<Identity> identities;
        for (const RsGroupMetaData& summary : summaries)
        {
            const RsGxsId id(summary.mGroupId);
            const bool own = rsIdentity->isOwnId(id);
            if (!own && !rsIdentity->isARegularContact(id)) continue;
            identities.append({QString::fromStdString(id.toStdString()), QString::fromUtf8(summary.mGroupName.c_str()), own});
        }
        RsQThreadUtils::postToObject([chooser, identities]() { if (chooser) chooser->setIdentities(identities); });
    });
}

void BugShareAssigneeChooser::createPopup()
{
    mPopup = new QFrame(this, Qt::Popup);
    mPopup->setFrameShape(QFrame::StyledPanel);
    // Clicking the chooser again closes the popup instead of opening it anew
    mPopup->setAttribute(Qt::WA_NoMouseReplay);
    mSearch = new QLineEdit(mPopup);
    mSearch->setPlaceholderText(tr("Search by name or ID"));
    mSearch->setClearButtonEnabled(true);
    mSearch->installEventFilter(this);
    mList = new QListWidget(mPopup);
    mList->setFocusPolicy(Qt::NoFocus);
    mList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mList->setUniformItemSizes(true);
    mList->setIconSize(AVATAR_SIZE);
    QVBoxLayout* layout = new QVBoxLayout(mPopup);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);
    layout->addWidget(mSearch);
    layout->addWidget(mList);
    connect(mSearch, &QLineEdit::textChanged, this, &BugShareAssigneeChooser::filterPopup);
    connect(mList, &QListWidget::itemClicked, this, &BugShareAssigneeChooser::choose);
}

void BugShareAssigneeChooser::showPopup()
{
    if (!mPopup) createPopup();
    {
        const QSignalBlocker blocker(mSearch);
        mSearch->clear();
    }
    filterPopup();

    const int rowHeight = qMax(mList->sizeHintForRow(0), fontMetrics().height());
    mList->setFixedHeight(POPUP_ROWS * rowHeight + 2 * mList->frameWidth());
    mPopup->resize(qBound(240, width(), 400), mPopup->sizeHint().height());

    // Open below the chooser, or above it if there is no room
    QPoint position = mapToGlobal(QPoint(0, height()));
    if (const QScreen* currentScreen = window()->windowHandle() ? window()->windowHandle()->screen() : nullptr)
    {
        const QRect available = currentScreen->availableGeometry();
        if (position.y() + mPopup->height() > available.bottom()) position.setY(mapToGlobal(QPoint(0, 0)).y() - mPopup->height());
        position.setY(qMax(position.y(), available.top()));
        position.setX(qMax(available.left(), qMin(position.x(), available.right() - mPopup->width())));
    }
    mPopup->move(position);
    mPopup->show();
    mSearch->setFocus(Qt::PopupFocusReason);
    mList->scrollToItem(mList->currentItem(), QAbstractItemView::PositionAtCenter);
}

void BugShareAssigneeChooser::hidePopup()
{
    if (mPopup) mPopup->hide();
    QComboBox::hidePopup();
}

void BugShareAssigneeChooser::filterPopup()
{
    const QString search = mSearch->text().trimmed();
    mList->clear();
    for (int index = 0; index < count(); ++index)
    {
        const QString id = itemData(index, ROLE_ID).toString();
        if (!itemText(index).contains(search, Qt::CaseInsensitive) && !id.startsWith(search, Qt::CaseInsensitive)) continue;
        QListWidgetItem* item = new QListWidgetItem(itemIcon(index), itemText(index), mList);
        item->setData(ROLE_INDEX, index);
        item->setToolTip(id);
        if (search.isEmpty() && index == currentIndex()) mList->setCurrentItem(item);
    }
    if (mList->count() == 0)
    {
        QListWidgetItem* item = new QListWidgetItem(tr("No matching contact"), mList);
        item->setFlags(Qt::NoItemFlags);
    }
    else if (!mList->currentItem())
    {
        mList->setCurrentRow(0);
    }
}

void BugShareAssigneeChooser::choose(QListWidgetItem* item)
{
    if (!item || !(item->flags() & Qt::ItemIsEnabled)) return;
    const int index = item->data(ROLE_INDEX).toInt();
    hidePopup();
    setCurrentIndex(index);
}

void BugShareAssigneeChooser::updateAvatar(const QString& id)
{
    const int index = findData(id, ROLE_ID);
    if (index < 0) return;
    const QIcon avatar = BugShareAvatars::instance()->icon(id);
    setItemIcon(index, avatar);
    if (!mPopup || !mPopup->isVisible()) return;
    for (int row = 0; row < mList->count(); ++row)
    {
        QListWidgetItem* item = mList->item(row);
        if ((item->flags() & Qt::ItemIsEnabled) && item->data(ROLE_INDEX).toInt() == index) item->setIcon(avatar);
    }
}

// The search field keeps the focus, so the keys that move in the list are passed on
bool BugShareAssigneeChooser::eventFilter(QObject* object, QEvent* event)
{
    if (object == mSearch && event->type() == QEvent::KeyPress)
    {
        switch (static_cast<QKeyEvent*>(event)->key())
        {
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
            QCoreApplication::sendEvent(mList, event);
            return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            choose(mList->currentItem());
            return true;
        default:
            break;
        }
    }
    return QComboBox::eventFilter(object, event);
}

void BugShareAssigneeChooser::setIdentities(QList<Identity> identities)
{
    std::sort(identities.begin(), identities.end(), [](const Identity& a, const Identity& b)
    {
        if (a.own != b.own) return a.own;
        const int order = QString::localeAwareCompare(a.name, b.name);
        return order != 0 ? order < 0 : a.id < b.id;
    });
    mIdentities = identities;
    rebuild(assigneeId(), assigneeName());
}

void BugShareAssigneeChooser::rebuild(const QString& id, const QString& name)
{
    const QSignalBlocker blocker(this);
    clear();
    addAssignee(tr("Unassigned"), QString(), QString());
    for (const Identity& identity : mIdentities)
    {
        QString text = identity.name;
        const auto sameName = [&identity](const Identity& other) { return other.name == identity.name; };
        if (std::count_if(mIdentities.begin(), mIdentities.end(), sameName) > 1) text += " (" + identity.id.left(8) + ")";
        if (identity.own) text = tr("%1 (you)").arg(text);
        addAssignee(text, identity.id, identity.name);
    }

    int index = id.isEmpty() && name.isEmpty() ? 0 : -1;
    if (!id.isEmpty()) index = findData(id, ROLE_ID);
    if (index < 0)
    {
        // Keep an assignee who is not in the list
        addAssignee(id.isEmpty() ? tr("%1 (typed name)").arg(name) : name, id, name);
        index = count() - 1;
    }
    setCurrentIndex(index);
    if (mPopup && mPopup->isVisible()) filterPopup();
}

void BugShareAssigneeChooser::addAssignee(const QString& text, const QString& id, const QString& name)
{
    addItem(BugShareAvatars::instance()->icon(id), text);
    const int index = count() - 1;
    setItemData(index, id, ROLE_ID);
    setItemData(index, name, ROLE_NAME);
    if (!id.isEmpty()) setItemData(index, id, Qt::ToolTipRole);
}
