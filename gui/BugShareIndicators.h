/*******************************************************************************
 * BugShareIndicators.h                                                        *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QColor>
#include <QIcon>
#include <QPalette>
#include <QStyledItemDelegate>
class QLabel;
struct BugShareIssue;

// Arrow icons for the priorities and colored tags for the statuses
namespace BugShareIndicators
{
    const int ROLE_HIDDEN = Qt::UserRole + 12; // True in the cells of a hidden issue
    // Empty if this version does not know the priority
    QIcon priorityIcon(const QString& priority);
    // The color of a status: the one the user has chosen, or the default for a light or dark palette
    QColor statusColor(const QString& status, const QPalette& palette);
    QColor defaultStatusColor(const QString& status, const QPalette& palette);
    // Text color that suits a tag of this color
    QColor statusTextColor(const QColor& background);
    void setStatusColor(const QString& status, const QColor& color);
    // Hidden issues are pale in the list. Call this after the background of the cell was painted.
    void setOpacity(QPainter* painter, const QModelIndex& index);
    // Shows how many bytes can still be added to the issue, or that it is too large. Returns false if it must not be saved.
    bool showSize(QLabel* label, const BugShareIssue& before, const BugShareIssue& after);
    // Width of a column that has room for every status
    int statusWidth(const QFont& font);
}

// Shows a cell as the icon of its priority. ROLE_VALUE holds the priority as it is stored.
class BugSharePriorityDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    static const int ROLE_VALUE = Qt::UserRole + 11;
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};

// Shows the text of a cell as a tag in the color of its status. ROLE_VALUE holds the status as it is stored.
class BugShareStatusDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    static const int ROLE_VALUE = BugSharePriorityDelegate::ROLE_VALUE;
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};
