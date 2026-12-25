/*******************************************************************************
 * BugShareNavigation.h                                                        *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QAbstractButton>
#include <QPixmap>
#include <QWidget>

// A row of the navigation: icon, text and the number of unread issues.
// It draws itself, so that it looks the same with every style sheet of RetroShare.
class BugShareNavigationItem : public QAbstractButton
{
    Q_OBJECT
public:
    explicit BugShareNavigationItem(const QString& text, QWidget* parent = nullptr);
    // The icon is drawn in the color of the text
    void setSymbol(const QString& path);
    // A colored tile with the first letter of the project
    void setProject(const QString& name, const QString& key);
    void setCount(int count);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
protected:
    void paintEvent(QPaintEvent* event) override;
    bool event(QEvent* event) override;
private:
    QPixmap mSymbol;
    QString mProjectName;
    QString mProjectKey;
    int mCount = 0;
};

// The colored tile of a project
class BugShareProjectTile : public QWidget
{
    Q_OBJECT
public:
    BugShareProjectTile(int size, QWidget* parent = nullptr);
    void setProject(const QString& name, const QString& key);
    static void paint(QPainter* painter, const QRect& rect, const QString& name, const QString& key);
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    QString mName;
    QString mKey;
};

// One line of text that is shortened instead of making the navigation wider
class BugShareNavigationLabel : public QWidget
{
    Q_OBJECT
public:
    enum Kind { Heading, Title, Text, Muted };
    BugShareNavigationLabel(Kind kind, const QString& text, QWidget* parent = nullptr);
    void setText(const QString& text);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    QFont textFont() const;
    Kind mKind;
    QString mText;
};
