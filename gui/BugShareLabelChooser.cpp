/*******************************************************************************
 * BugShareLabelChooser.cpp                                                    *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareLabelChooser.h"
#include "BugShareLabels.h"
#include "BugSharePopup.h"
#include <QCoreApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
    const int ROLE_LABEL = Qt::UserRole;   // Label of the row, empty if the row is only a hint
    const int ROLE_NEW = Qt::UserRole + 1; // The row adds the text of the search field
    const int POPUP_ROWS = 8;

    QIcon colorIcon(const QColor& color)
    {
        QPixmap pixmap(32, 32);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(pixmap.rect(), 6, 6);
        return QIcon(pixmap);
    }
}

BugShareLabelChooser::BugShareLabelChooser(QWidget* parent) : QLineEdit(parent)
{
    setReadOnly(true);
    setCursor(Qt::PointingHandCursor);
    setLabelList(QStringList());
    connect(BugShareLabels::instance(), &BugShareLabels::colorsChanged, this, [this]()
    {
        update();
        if (mList) mList->viewport()->update();
    });
}

void BugShareLabelChooser::setLabels(const QString& labels)
{
    setLabelList(BugShareLabels::split(labels));
}

QString BugShareLabelChooser::labels() const
{
    return BugShareLabels::join(mLabels);
}

void BugShareLabelChooser::setLabelList(const QStringList& labels)
{
    mLabels = labels;
    setPlaceholderText(labels.isEmpty() ? tr("Click to add labels") : QString());
    setToolTip(labels.join("\n"));
    update();
    emit labelsChanged();
}

void BugShareLabelChooser::paintEvent(QPaintEvent* event)
{
    QLineEdit::paintEvent(event);
    if (mLabels.isEmpty()) return;
    QPainter painter(this);
    painter.setPen(palette().color(QPalette::Text));
    BugShareLabels::instance()->paint(&painter, rect().adjusted(4, 2, -4, -2), mLabels, font());
}

void BugShareLabelChooser::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) openPopup();
}

void BugShareLabelChooser::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Down)
    {
        openPopup();
        return;
    }
    QLineEdit::keyPressEvent(event);
}

void BugShareLabelChooser::contextMenuEvent(QContextMenuEvent* event)
{
    event->accept(); // The menu for editing text has no use here
}

void BugShareLabelChooser::createPopup()
{
    mPopup = new QFrame(this, Qt::Popup);
    mPopup->setFrameShape(QFrame::StyledPanel);
    mPopup->setCursor(Qt::ArrowCursor);
    // Clicking the chooser again closes the popup instead of opening it anew
    mPopup->setAttribute(Qt::WA_NoMouseReplay);
    mSearch = new QLineEdit(mPopup);
    mSearch->setPlaceholderText(tr("Search or add a label"));
    mSearch->setClearButtonEnabled(true);
    mSearch->installEventFilter(this);
    mList = new QListWidget(mPopup);
    mList->setFocusPolicy(Qt::NoFocus);
    mList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mList->setItemDelegate(new BugShareLabelDelegate(mList));

    mColorTitle = new QLabel(mPopup);
    mColorTitle->setTextFormat(Qt::PlainText);
    mColorRow = new QWidget(mPopup);
    QHBoxLayout* colorLayout = new QHBoxLayout(mColorRow);
    colorLayout->setContentsMargins(0, 0, 0, 0);
    colorLayout->setSpacing(2);
    for (const QColor& color : BugShareLabels::palette())
    {
        QToolButton* button = new QToolButton(mColorRow);
        button->setAutoRaise(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setIcon(colorIcon(color));
        button->setIconSize(QSize(16, 16));
        connect(button, &QToolButton::clicked, this, [this, color]() { chooseColor(color); });
        colorLayout->addWidget(button);
    }
    colorLayout->addStretch();

    QVBoxLayout* layout = new QVBoxLayout(mPopup);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);
    layout->addWidget(mSearch);
    layout->addWidget(mList);
    layout->addWidget(mColorTitle);
    layout->addWidget(mColorRow);
    connect(mSearch, &QLineEdit::textChanged, this, [this]() { fillList(); });
    connect(mList, &QListWidget::itemClicked, this, &BugShareLabelChooser::activate);
    connect(mList, &QListWidget::currentItemChanged, this, &BugShareLabelChooser::updateColorRow);
}

void BugShareLabelChooser::openPopup()
{
    if (!mPopup) createPopup();
    {
        const QSignalBlocker blocker(mSearch);
        mSearch->clear();
    }
    fillList();
    mList->setFixedHeight(POPUP_ROWS * (BugShareLabels::tagHeight(font()) + 6) + 2 * mList->frameWidth());
    mPopup->resize(qBound(qMax(240, mPopup->sizeHint().width()), width(), 400), mPopup->sizeHint().height());
    BugSharePopup::place(mPopup, this);
    mPopup->show();
    mSearch->setFocus(Qt::PopupFocusReason);
}

void BugShareLabelChooser::fillList(const QString& currentLabel)
{
    QStringList labels = BugShareLabels::instance()->knownLabels();
    for (const QString& label : mLabels)
    {
        if (!labels.contains(label, Qt::CaseInsensitive)) labels.append(label);
    }
    labels.sort(Qt::CaseInsensitive);

    const QString search = mSearch->text().simplified();
    mList->clear();
    for (const QString& label : labels)
    {
        if (!label.contains(search, Qt::CaseInsensitive)) continue;
        QListWidgetItem* item = new QListWidgetItem(label, mList);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        item->setData(Qt::CheckStateRole, mLabels.contains(label, Qt::CaseInsensitive) ? Qt::Checked : Qt::Unchecked);
        item->setData(ROLE_LABEL, label);
        if (label.compare(currentLabel.isEmpty() ? search : currentLabel, Qt::CaseInsensitive) == 0) mList->setCurrentItem(item);
    }
    const QStringList typed = BugShareLabels::split(search);
    if (!typed.isEmpty() && !(typed.size() == 1 && labels.contains(typed.first(), Qt::CaseInsensitive)))
    {
        QListWidgetItem* item = new QListWidgetItem(tr("Add \"%1\"").arg(BugShareLabels::join(typed)), mList);
        item->setData(ROLE_NEW, true);
        item->setData(BugShareLabelDelegate::ROLE_PLAIN_TEXT, true);
    }
    if (mList->count() == 0)
    {
        QListWidgetItem* item = new QListWidgetItem(tr("No labels yet. Type a name to add one."), mList);
        item->setFlags(Qt::NoItemFlags);
        item->setData(BugShareLabelDelegate::ROLE_PLAIN_TEXT, true);
    }
    else if (!mList->currentItem())
    {
        mList->setCurrentRow(0);
    }
    if (mList->currentItem()) mList->scrollToItem(mList->currentItem());
    updateColorRow();
}

QString BugShareLabelChooser::currentLabel() const
{
    const QListWidgetItem* item = mList->currentItem();
    return item ? item->data(ROLE_LABEL).toString() : QString();
}

void BugShareLabelChooser::updateColorRow()
{
    const QString label = currentLabel();
    mColorTitle->setText(label.isEmpty() ? tr("Color") : tr("Color of \"%1\"").arg(mColorTitle->fontMetrics().elidedText(label, Qt::ElideRight, 140)));
    mColorTitle->setEnabled(!label.isEmpty());
    mColorRow->setEnabled(!label.isEmpty());
}

void BugShareLabelChooser::activate(QListWidgetItem* item)
{
    if (!item || !(item->flags() & Qt::ItemIsEnabled)) return;
    QStringList labels = mLabels;
    QString current = item->data(ROLE_LABEL).toString();
    if (item->data(ROLE_NEW).toBool())
    {
        const QStringList typed = BugShareLabels::split(mSearch->text());
        const QStringList known = BugShareLabels::instance()->knownLabels();
        for (QString label : typed)
        {
            // Use the existing spelling of a known label
            for (const QString& other : known) if (other.compare(label, Qt::CaseInsensitive) == 0) label = other;
            if (!labels.contains(label, Qt::CaseInsensitive)) labels.append(label);
            current = label;
        }
    }
    else if (mLabels.contains(current, Qt::CaseInsensitive))
    {
        for (int i = labels.size() - 1; i >= 0; --i) if (labels[i].compare(current, Qt::CaseInsensitive) == 0) labels.removeAt(i);
    }
    else
    {
        labels.append(current);
    }
    setLabelList(labels);
    {
        const QSignalBlocker blocker(mSearch);
        mSearch->clear();
    }
    fillList(current);
}

void BugShareLabelChooser::chooseColor(const QColor& color)
{
    QString error;
    if (!BugShareLabels::instance()->setColor(currentLabel(), color, &error))
    {
        mPopup->hide();
        QMessageBox::warning(this, tr("BugShare"), error);
    }
}

// The search field keeps the focus, so the keys that move in the list are passed on
bool BugShareLabelChooser::eventFilter(QObject* object, QEvent* event)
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
            activate(mList->currentItem());
            return true;
        default:
            break;
        }
    }
    return QLineEdit::eventFilter(object, event);
}
