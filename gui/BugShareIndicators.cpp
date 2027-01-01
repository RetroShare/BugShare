/*******************************************************************************
 * BugShareIndicators.cpp                                                      *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareIndicators.h"
#include "BugShareIssue.h"
#include "BugShareSettings.h"
#include "BugShareSharing.h"
#include <QApplication>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

namespace
{
    const int ICON_SIZE = 16;
    const int CELL_MARGIN = 4;
    const int TAG_PADDING = 6;

    // Draws the arrows or bars of a priority in a square. Returns false if the priority is unknown.
    bool paintPriority(QPainter* painter, const QRectF& rect, const QString& priority, const QColor& selectedColor = QColor())
    {
        const int level = BugShareIssue::priorities().indexOf(priority); // From highest to lowest
        if (level < 0) return false;
        static const QColor colors[] = {QColor(0xe3, 0x49, 0x35), QColor(0xf1, 0x5b, 0x50), QColor(0xe2, 0x9a, 0x00), QColor(0x38, 0x8b, 0xff), QColor(0x1d, 0x7a, 0xfc)};

        // In a square of 16 x 16
        QPainterPath path;
        const auto addArrow = [&path](qreal tip, qreal ends)
        {
            path.moveTo(3, ends);
            path.lineTo(8, tip);
            path.lineTo(13, ends);
        };
        const auto addBar = [&path](qreal y)
        {
            path.moveTo(3, y);
            path.lineTo(13, y);
        };
        switch (level)
        {
        case 0: addArrow(3.5, 7); addArrow(8.5, 12); break;
        case 1: addArrow(6, 9.5); break;
        case 2: addBar(6); addBar(10); break;
        case 3: addArrow(10, 6.5); break;
        default: addArrow(7.5, 4); addArrow(12.5, 9); break;
        }

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->translate(rect.topLeft());
        painter->scale(rect.width() / 16, rect.height() / 16);
        painter->setPen(QPen(selectedColor.isValid() ? selectedColor : colors[level], 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(path);
        painter->restore();
        return true;
    }

    QString statusSetting(const QString& status)
    {
        return "bugshare/statusColors/" + status;
    }

    qreal luminance(const QColor& color)
    {
        const auto linear = [](qreal value) { return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4); };
        return 0.2126 * linear(color.redF()) + 0.7152 * linear(color.greenF()) + 0.0722 * linear(color.blueF());
    }

    struct TagColors
    {
        const char* status;
        QColor background;
        QColor text;
        QColor darkBackground;
        QColor darkText;
    };

    // Pale tags with colored text, and the reverse in the dark styles
    const TagColors DEFAULT_COLORS[] = {
        {"To do", QColor(0xf1, 0xf2, 0xf4), QColor(0x44, 0x54, 0x6f), QColor(0x45, 0x4f, 0x59), QColor(0xc7, 0xd1, 0xdb)},
        {"In progress", QColor(0xe9, 0xf2, 0xff), QColor(0x00, 0x55, 0xcc), QColor(0x09, 0x32, 0x6c), QColor(0x85, 0xb8, 0xff)},
        {"In review", QColor(0xf3, 0xf0, 0xff), QColor(0x5e, 0x4d, 0xb2), QColor(0x35, 0x2c, 0x63), QColor(0xb8, 0xac, 0xf6)},
        {"Done", QColor(0xdf, 0xfc, 0xf0), QColor(0x21, 0x6e, 0x4e), QColor(0x16, 0x4b, 0x35), QColor(0x7e, 0xe2, 0xb8)}
    };

    QFont tagFont(QFont font)
    {
        font.setBold(true);
        if (font.pointSizeF() > 0) font.setPointSizeF(font.pointSizeF() * 0.85); else font.setPixelSize(qMax(1, font.pixelSize() * 85 / 100));
        return font;
    }

    int tagWidth(const QFontMetrics& metrics, const QString& text)
    {
        return metrics.boundingRect(text).width() + 2 + 2 * TAG_PADDING;
    }

    // Draws the background and the selection of a cell without its text
    void paintCell(QPainter* painter, QStyleOptionViewItem item)
    {
        item.text.clear();
        const QStyle* style = item.widget ? item.widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &item, painter, item.widget);
    }
}

QIcon BugShareIndicators::priorityIcon(const QString& priority)
{
    QIcon icon;
    for (const int scale : {1, 2, 3})
    {
        QPixmap pixmap(ICON_SIZE * scale, ICON_SIZE * scale);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        if (!paintPriority(&painter, QRectF(pixmap.rect()), priority)) return QIcon();
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

QColor BugShareIndicators::statusColor(const QString& status, const QPalette& palette)
{
    const QColor color(BugShareSettings::settings().value(statusSetting(status)).toString());
    return color.isValid() ? color : defaultStatusColor(status, palette);
}

QColor BugShareIndicators::defaultStatusColor(const QString& status, const QPalette& palette)
{
    const bool dark = qGray(palette.color(QPalette::Base).rgb()) < 128;
    for (const TagColors& colors : DEFAULT_COLORS)
    {
        if (status == QLatin1String(colors.status)) return dark ? colors.darkBackground : colors.background;
    }
    return dark ? DEFAULT_COLORS[0].darkBackground : DEFAULT_COLORS[0].background;
}

QColor BugShareIndicators::statusTextColor(const QColor& background)
{
    for (const TagColors& colors : DEFAULT_COLORS)
    {
        if (background == colors.background) return colors.text;
        if (background == colors.darkBackground) return colors.darkText;
    }
    // A dark tone of a pale color, otherwise dark or white, whichever has more contrast
    const qreal light = luminance(background);
    if (light > 0.7 && background.hslSaturation() > 40) return QColor::fromHsl(background.hslHue(), 180, 65);
    const QColor dark(0x17, 0x2b, 0x4d);
    return (light + 0.05) / (luminance(dark) + 0.05) >= 1.05 / (light + 0.05) ? dark : QColor(Qt::white);
}

void BugShareIndicators::setStatusColor(const QString& status, const QColor& color)
{
    // A default color is not stored, so that it follows the style and later versions
    bool isDefault = false;
    for (const TagColors& colors : DEFAULT_COLORS)
    {
        if (status == QLatin1String(colors.status)) isDefault = color == colors.background || color == colors.darkBackground;
    }
    if (isDefault) BugShareSettings::settings().remove(statusSetting(status)); else BugShareSettings::settings().setValue(statusSetting(status), color.name());
}

bool BugShareIndicators::showSize(QLabel* label, const BugShareIssue& before, const BugShareIssue& after)
{
    const int remaining = BugShareSharing::remainingBytes(after);
    const QLocale locale;
    label->setText(remaining >= 0 ? QCoreApplication::translate("BugShareIndicators", "%1 bytes remain for the description.").arg(locale.toString(remaining))
        : QCoreApplication::translate("BugShareIndicators", "Too long for a RetroShare message. Remove %1 bytes.").arg(locale.toString(-remaining)));
    // Red can be read on light and dark backgrounds in this tone
    label->setStyleSheet(remaining >= 0 ? QString() : QString("color: #e2483d;"));
    return !BugShareSharing::isTooLarge(before, after);
}

void BugShareIndicators::setOpacity(QPainter* painter, const QModelIndex& index)
{
    if (index.data(ROLE_HIDDEN).toBool()) painter->setOpacity(0.45);
}

int BugShareIndicators::statusWidth(const QFont& font)
{
    const QFontMetrics metrics(tagFont(font));
    int width = 0;
    for (const QString& status : BugShareIssue::statuses()) width = qMax(width, tagWidth(metrics, BugShareIssue::displayName(status).toUpper()));
    return width + 3 * CELL_MARGIN;
}

void BugSharePriorityDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const QString priority = index.data(ROLE_VALUE).toString();
    if (!BugShareIssue::priorities().contains(priority))
    {
        QStyledItemDelegate::paint(painter, option, index);
        return;
    }
    QStyleOptionViewItem item = option;
    initStyleOption(&item, index);
    paintCell(painter, item);
    QRect icon(0, 0, ICON_SIZE, ICON_SIZE);
    icon.moveCenter(item.rect.center());
    painter->save();
    BugShareIndicators::setOpacity(painter, index);
    // The colors are hard to see on the selection
    paintPriority(painter, icon, priority, item.state & QStyle::State_Selected ? item.palette.color(QPalette::HighlightedText) : QColor());
    painter->restore();
}

void BugShareStatusDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem item = option;
    initStyleOption(&item, index);
    paintCell(painter, item);
    if (item.text.isEmpty()) return;

    const QFont font = tagFont(item.font);
    const QFontMetrics metrics(font);
    const QString text = item.text.toUpper();
    const int width = qMin(tagWidth(metrics, text), item.rect.width() - 2 * CELL_MARGIN);
    const int height = qMin(metrics.height() + 4, item.rect.height());
    if (width <= 0) return;
    const QRect tag(item.rect.left() + CELL_MARGIN, item.rect.top() + (item.rect.height() - height) / 2, width, height);
    const QColor background = BugShareIndicators::statusColor(index.data(ROLE_VALUE).toString(), item.palette);
    painter->save();
    BugShareIndicators::setOpacity(painter, index);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(background);
    painter->drawRoundedRect(tag, 3, 3);
    painter->setPen(BugShareIndicators::statusTextColor(background));
    painter->setFont(font);
    painter->drawText(tag, Qt::AlignCenter, metrics.elidedText(text, Qt::ElideRight, qMax(0, width - 2 * TAG_PADDING + 2)));
    painter->restore();
}
