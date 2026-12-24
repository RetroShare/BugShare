/*******************************************************************************
 * BugShareLabels.cpp                                                          *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareLabels.h"
#include <QApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QSaveFile>
#include <retroshare/rsinit.h>

namespace
{
    const int TAG_PADDING = 6;
    const int TAG_SPACING = 4;

    QString labelsPath()
    {
        return QString::fromStdString(RsAccounts::AccountDirectory() + "/bugshare_labels.json");
    }

    int textWidth(const QFontMetrics& metrics, const QString& text)
    {
        return metrics.boundingRect(text).width() + 2;
    }
}

BugShareLabels* BugShareLabels::instance()
{
    static BugShareLabels* labels = new BugShareLabels(QCoreApplication::instance());
    return labels;
}

BugShareLabels::BugShareLabels(QObject* parent) : QObject(parent)
{
    load();
}

QStringList BugShareLabels::split(const QString& labels)
{
    QStringList result;
    for (const QString& part : labels.split(','))
    {
        const QString label = part.simplified();
        if (!label.isEmpty() && !result.contains(label, Qt::CaseInsensitive)) result.append(label);
    }
    return result;
}

QString BugShareLabels::join(const QStringList& labels)
{
    return labels.join(", ");
}

const QList<QColor>& BugShareLabels::palette()
{
    static const QList<QColor> colors = {
        QColor(0xc9, 0x37, 0x2c), // Red
        QColor(0xd9, 0x73, 0x0d), // Orange
        QColor(0xf5, 0xcd, 0x47), // Yellow
        QColor(0x5b, 0x7f, 0x24), // Olive
        QColor(0x1f, 0x84, 0x5a), // Green
        QColor(0x22, 0x7d, 0x9b), // Teal
        QColor(0x0c, 0x66, 0xe4), // Blue
        QColor(0x6e, 0x5d, 0xc6), // Purple
        QColor(0xae, 0x47, 0x87), // Magenta
        QColor(0x62, 0x6f, 0x86)  // Grey
    };
    return colors;
}

QColor BugShareLabels::color(const QString& label) const
{
    const QString key = label.toLower();
    const auto chosen = mColors.constFind(key);
    if (chosen != mColors.constEnd()) return chosen.value();
    const auto shared = mProjectColors.constFind(key);
    if (shared != mProjectColors.constEnd()) return shared.value();

    // FNV-1a, because the result of qHash() can differ between runs
    quint32 hash = 2166136261u;
    for (const char byte : key.toUtf8()) hash = (hash ^ static_cast<uchar>(byte)) * 16777619u;
    return palette().at(static_cast<int>(hash % static_cast<quint32>(palette().size())));
}

bool BugShareLabels::setColor(const QString& label, const QColor& color, QString* error)
{
    const QHash<QString, QColor> previous = mColors;
    mColors.insert(label.toLower(), color);
    if (!save(error))
    {
        mColors = previous;
        return false;
    }
    emit colorsChanged();
    emit colorChosen();
    return true;
}

QHash<QString, QColor> BugShareLabels::chosenColors() const
{
    return mColors;
}

void BugShareLabels::setProjectColors(const QHash<QString, QColor>& colors)
{
    if (colors == mProjectColors) return;
    mProjectColors = colors;
    emit colorsChanged();
}

void BugShareLabels::setKnownLabels(const QStringList& labels)
{
    mKnownLabels = labels;
    mKnownLabels.sort(Qt::CaseInsensitive);
}

QStringList BugShareLabels::knownLabels() const
{
    return mKnownLabels;
}

int BugShareLabels::tagHeight(const QFont& font)
{
    return QFontMetrics(font).height() + 2;
}

void BugShareLabels::paint(QPainter* painter, const QRect& rect, const QStringList& labels, const QFont& font) const
{
    const QFontMetrics metrics(font);
    const int height = qMin(tagHeight(font), rect.height());
    painter->save();
    painter->setClipRect(rect, Qt::IntersectClip);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setFont(font);
    int x = rect.left();
    for (int i = 0; i < labels.size(); ++i)
    {
        const int hidden = labels.size() - i - 1;
        const int reserved = hidden > 0 ? textWidth(metrics, QString("+%1").arg(hidden)) + TAG_SPACING : 0;
        const int available = rect.right() + 1 - x - reserved;
        int width = textWidth(metrics, labels[i]) + 2 * TAG_PADDING;
        if (width > available)
        {
            if (i > 0)
            {
                painter->drawText(QRect(x, rect.top(), rect.right() + 1 - x, rect.height()), Qt::AlignLeft | Qt::AlignVCenter, QString("+%1").arg(hidden + 1));
                break;
            }
            width = available;
        }
        const QRect tag(x, rect.top() + (rect.height() - height) / 2, width, height);
        const QColor background = color(labels[i]);
        const QPen textPen = painter->pen();
        painter->setPen(Qt::NoPen);
        painter->setBrush(background);
        painter->drawRoundedRect(tag, 3, 3);
        painter->setPen(qGray(background.rgb()) > 150 ? QColor(0x17, 0x2b, 0x4d) : QColor(Qt::white));
        painter->drawText(tag, Qt::AlignCenter, metrics.elidedText(labels[i], Qt::ElideRight, qMax(0, width - 2 * TAG_PADDING + 2)));
        painter->setPen(textPen);
        x += width + TAG_SPACING;
    }
    painter->restore();
}

void BugShareLabels::load()
{
    QFile file(labelsPath());
    if (!file.open(QIODevice::ReadOnly)) return;
    const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
    for (auto it = object.begin(); it != object.end(); ++it)
    {
        const QColor color(it.value().toString());
        if (color.isValid()) mColors.insert(it.key(), color);
    }
}

bool BugShareLabels::save(QString* error) const
{
    QJsonObject object;
    for (auto it = mColors.begin(); it != mColors.end(); ++it) object[it.key()] = it.value().name();
    QSaveFile file(labelsPath());
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(object).toJson(QJsonDocument::Indented)) < 0 || !file.commit())
    {
        if (error) *error = tr("Could not save BugShare data to the RetroShare profile.");
        return false;
    }
    return true;
}

void BugShareLabelDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    if (index.data(ROLE_PLAIN_TEXT).toBool())
    {
        QStyledItemDelegate::paint(painter, option, index);
        return;
    }
    QStyleOptionViewItem item = option;
    initStyleOption(&item, index);
    const QStringList labels = BugShareLabels::split(item.text);
    item.text.clear();
    const QStyle* style = item.widget ? item.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &item, painter, item.widget);

    QRect rect = item.rect.adjusted(4, 0, -4, 0);
    if (item.features & QStyleOptionViewItem::HasCheckIndicator)
    {
        rect.setLeft(style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &item, item.widget).right() + 7);
    }
    painter->save();
    painter->setPen(item.palette.color(item.state & QStyle::State_Selected ? QPalette::HighlightedText : QPalette::Text));
    BugShareLabels::instance()->paint(painter, rect, labels, item.font);
    painter->restore();
}

QSize BugShareLabelDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QSize size = QStyledItemDelegate::sizeHint(option, index);
    size.setHeight(qMax(size.height(), BugShareLabels::tagHeight(option.font) + 4));
    return size;
}
