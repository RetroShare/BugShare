/*******************************************************************************
 * BugShareLabels.h                                                            *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QColor>
#include <QHash>
#include <QObject>
#include <QRect>
#include <QStringList>
#include <QStyledItemDelegate>

class QPainter;

// Splits the labels of an issue, gives every label a color and draws them as colored tags.
// A label has the same color everywhere. The user can replace the automatic color.
class BugShareLabels : public QObject
{
    Q_OBJECT
public:
    static BugShareLabels* instance();

    // Labels are stored as one text, separated by commas
    static QStringList split(const QString& labels);
    static QString join(const QStringList& labels);
    static const QList<QColor>& palette();

    QColor color(const QString& label) const;
    bool setColor(const QString& label, const QColor& color, QString* error = nullptr);

    // Colors the user has chosen, by lower case label
    QHash<QString, QColor> chosenColors() const;
    // Colors that came with the open project. A color chosen by the user goes first.
    void setProjectColors(const QHash<QString, QColor>& colors);

    // Labels of the open project, offered when the user picks labels
    void setKnownLabels(const QStringList& labels);
    QStringList knownLabels() const;

    // Draws as many tags as fit and the number of the others
    void paint(QPainter* painter, const QRect& rect, const QStringList& labels, const QFont& font) const;
    static int tagHeight(const QFont& font);
signals:
    void colorsChanged();
    void colorChosen();
private:
    explicit BugShareLabels(QObject* parent);
    void load();
    bool save(QString* error) const;
    QHash<QString, QColor> mColors; // Chosen colors by lower case label
    QHash<QString, QColor> mProjectColors;
    QStringList mKnownLabels;
};

// Shows the text of a cell as label tags. Cells with ROLE_PLAIN_TEXT are drawn normally.
class BugShareLabelDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    static const int ROLE_PLAIN_TEXT = Qt::UserRole + 10;
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};
