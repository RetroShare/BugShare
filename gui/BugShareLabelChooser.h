/*******************************************************************************
 * BugShareLabelChooser.h                                                      *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QLineEdit>
#include <QStringList>

class QFrame;
class QLabel;
class QListWidget;
class QListWidgetItem;

// Shows the labels of an issue as colored tags. A click opens a list to search, add and
// remove labels and to change their colors. The own text of the line edit is not used.
class BugShareLabelChooser : public QLineEdit
{
    Q_OBJECT
public:
    explicit BugShareLabelChooser(QWidget* parent = nullptr);
    void setLabels(const QString& labels);
    QString labels() const;
signals:
    void labelsChanged();
protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    bool eventFilter(QObject* object, QEvent* event) override;
private slots:
    void updateColorRow();
    void activate(QListWidgetItem* item);
private:
    void createPopup();
    void openPopup();
    void fillList(const QString& currentLabel = QString());
    void setLabelList(const QStringList& labels);
    QString currentLabel() const;
    void chooseColor(const QColor& color);
    QStringList mLabels;
    QFrame* mPopup = nullptr;
    QLineEdit* mSearch = nullptr;
    QListWidget* mList = nullptr;
    QLabel* mColorTitle = nullptr;
    QWidget* mColorRow = nullptr;
};
