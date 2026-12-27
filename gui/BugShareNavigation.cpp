/*******************************************************************************
 * BugShareNavigation.cpp                                                      *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareNavigation.h"
#include <QEvent>
#include <QFontInfo>
#include <QPainter>

namespace
{
    const int ROW_HEIGHT = 34;
    const int ICON_SIZE = 20;
    const int MARGIN = 10;
    const int GAP = 10;
    const qreal MINIMUM_POINT_SIZE = 10; // The default font of Windows is only 8 points

    // The font of the widget, but large enough to read well
    QFont readableFont(const QWidget* widget, qreal scale = 1)
    {
        QFont font = widget->font();
        font.setPointSizeF(qMax(MINIMUM_POINT_SIZE, QFontInfo(font).pointSizeF()) * scale);
        return font;
    }

    // The text color is light in the dark styles
    bool isDark(const QWidget* widget)
    {
        return widget->palette().color(QPalette::WindowText).lightness() > 127;
    }

    QColor textColor(const QWidget* widget, int percent)
    {
        QColor color = widget->palette().color(QPalette::WindowText);
        color.setAlphaF(color.alphaF() * percent / 100);
        return color;
    }

    QColor accentColor(const QWidget* widget)
    {
        return isDark(widget) ? QColor(0x57, 0x9d, 0xff) : QColor(0x0c, 0x66, 0xe4);
    }
}

BugShareNavigationItem::BugShareNavigationItem(const QString& text, QWidget* parent) : QAbstractButton(parent)
{
    setText(text);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);
}

void BugShareNavigationItem::setSymbol(const QString& path)
{
    mSymbol = QPixmap(path);
    update();
}

void BugShareNavigationItem::setProject(const QString& name, const QString& key)
{
    mProjectName = name;
    mProjectKey = key;
    update();
}

void BugShareNavigationItem::setCount(int count)
{
    mCount = count;
    update();
}

QSize BugShareNavigationItem::sizeHint() const
{
    const QFontMetrics metrics(readableFont(this));
    return QSize(MARGIN * 2 + ICON_SIZE + GAP + metrics.horizontalAdvance(text()), qMax(ROW_HEIGHT, metrics.height() + 12));
}

QSize BugShareNavigationItem::minimumSizeHint() const
{
    return QSize(MARGIN * 2 + ICON_SIZE, sizeHint().height());
}

bool BugShareNavigationItem::event(QEvent* event)
{
    if (event->type() == QEvent::HoverEnter || event->type() == QEvent::HoverLeave) update();
    return QAbstractButton::event(event);
}

void BugShareNavigationItem::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    const QColor accent = accentColor(this);
    const QColor foreground = isChecked() ? accent : textColor(this, 85);

    QColor background = isChecked() ? accent : textColor(this, 100);
    background.setAlphaF(isDown() ? 0.20 : isChecked() ? 0.14 : 0.08);
    painter.setPen(Qt::NoPen);
    if (isChecked() || isDown() || underMouse())
    {
        painter.setBrush(background);
        painter.drawRoundedRect(rect(), 4, 4);
    }
    if (isChecked())
    {
        painter.setBrush(accent);
        painter.drawRoundedRect(QRectF(0, 6, 3, height() - 12), 1.5, 1.5);
    }

    const QRect iconRect(MARGIN, (height() - ICON_SIZE) / 2, ICON_SIZE, ICON_SIZE);
    if (!mSymbol.isNull())
    {
        const qreal ratio = devicePixelRatioF();
        QPixmap symbol = mSymbol.scaled(iconRect.size() * ratio, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        QPainter tint(&symbol);
        tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tint.fillRect(symbol.rect(), foreground);
        tint.end();
        painter.drawPixmap(iconRect, symbol);
    }
    else BugShareProjectTile::paint(&painter, iconRect, mProjectName, mProjectKey);

    const QFont plainFont = readableFont(this);
    QFont itemFont = plainFont;
    itemFont.setBold(mCount > 0);
    int right = width() - MARGIN;
    if (mCount > 0)
    {
        QFont countFont = itemFont;
        countFont.setPointSizeF(countFont.pointSizeF() * 0.9);
        const QFontMetrics metrics(countFont);
        const QString count = mCount > 99 ? QString("99+") : QString::number(mCount);
        const int badgeHeight = metrics.height() + 2;
        const int badgeWidth = qMax(badgeHeight, metrics.horizontalAdvance(count) + 10);
        const QRect badge(right - badgeWidth, (height() - badgeHeight) / 2, badgeWidth, badgeHeight);
        painter.setPen(Qt::NoPen);
        painter.setBrush(accent);
        painter.drawRoundedRect(badge, badgeHeight / 2.0, badgeHeight / 2.0);
        painter.setPen(isDark(this) ? QColor(0x1d, 0x21, 0x25) : QColor(Qt::white));
        painter.setFont(countFont);
        painter.drawText(badge, Qt::AlignCenter, count);
        right = badge.left() - GAP;
    }

    painter.setFont(itemFont);
    painter.setPen(foreground);
    const int left = iconRect.right() + 1 + GAP;
    const QFontMetrics metrics(itemFont);
    const QString shown = metrics.elidedText(text(), Qt::ElideRight, right - left);
    painter.drawText(QRect(left, 0, right - left, height()), Qt::AlignVCenter | Qt::TextSingleLine, shown);

    // Tells two projects with the same name apart, if there is room
    const int keyLeft = left + metrics.horizontalAdvance(shown) + 8;
    if (!mProjectKey.isEmpty() && keyLeft + QFontMetrics(plainFont).horizontalAdvance(mProjectKey) <= right)
    {
        painter.setFont(plainFont);
        painter.setPen(textColor(this, 55));
        painter.drawText(QRect(keyLeft, 0, right - keyLeft, height()), Qt::AlignVCenter | Qt::TextSingleLine, mProjectKey);
    }

    if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange))
    {
        painter.setPen(accent);
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
    }
}

BugShareProjectTile::BugShareProjectTile(int size, QWidget* parent) : QWidget(parent)
{
    setFixedSize(size, size);
}

void BugShareProjectTile::setProject(const QString& name, const QString& key)
{
    mName = name;
    mKey = key;
    update();
}

void BugShareProjectTile::paint(QPainter* painter, const QRect& rect, const QString& name, const QString& key)
{
    static const QList<QColor> colors = {QColor(0x6e, 0x5d, 0xc6), QColor(0x0c, 0x66, 0xe4), QColor(0x1f, 0x84, 0x5a), QColor(0xc2, 0x51, 0x00), QColor(0xae, 0x47, 0x87), QColor(0x22, 0x7d, 0x9b), QColor(0xc9, 0x37, 0x2c)};
    // Not qHash(), which gives other values after every start
    quint32 hash = 2166136261u;
    for (const QChar& character : key + name) hash = (hash ^ character.unicode()) * 16777619u;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors[static_cast<int>((hash >> 16) % static_cast<quint32>(colors.size()))]);
    painter->drawRoundedRect(rect, 4, 4);
    QFont font = painter->font();
    font.setBold(true);
    font.setPixelSize(rect.height() * 6 / 10);
    painter->setFont(font);
    painter->setPen(Qt::white);
    painter->drawText(rect, Qt::AlignCenter, (name.isEmpty() ? key : name).left(1).toUpper());
    painter->restore();
}

void BugShareProjectTile::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    paint(&painter, rect(), mName, mKey);
}

BugShareNavigationLabel::BugShareNavigationLabel(Kind kind, const QString& text, QWidget* parent) : QWidget(parent), mKind(kind)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setText(text);
}

void BugShareNavigationLabel::setText(const QString& text)
{
    mText = text;
    setAccessibleName(text);
    updateGeometry();
    update();
}

QFont BugShareNavigationLabel::textFont() const
{
    QFont result = readableFont(this, mKind == Heading ? 0.9 : mKind == Title ? 1.25 : mKind == Muted ? 0.95 : 1.0);
    result.setBold(mKind == Heading || mKind == Title);
    return result;
}

QSize BugShareNavigationLabel::sizeHint() const
{
    const QFontMetrics metrics(textFont());
    const QMargins margins = contentsMargins();
    return QSize(metrics.horizontalAdvance(mText) + 1 + margins.left() + margins.right(), metrics.height() + margins.top() + margins.bottom());
}

QSize BugShareNavigationLabel::minimumSizeHint() const
{
    return QSize(20, sizeHint().height());
}

void BugShareNavigationLabel::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setFont(textFont());
    painter.setPen(textColor(this, mKind == Title ? 100 : mKind == Text ? 85 : 65));
    painter.drawText(contentsRect(), Qt::AlignVCenter | Qt::TextSingleLine, painter.fontMetrics().elidedText(mText, Qt::ElideRight, contentsRect().width()));
}
