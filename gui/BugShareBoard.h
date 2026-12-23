/*******************************************************************************
 * BugShareBoard.h                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QList>
#include <QWidget>
#include "BugShareIssue.h"

class QHBoxLayout;
class QListWidgetItem;

// Shows the issues as cards in one column per status. Dragging a card to another column asks for
// a new status with moveRequested(). The card moves when the issues are set again.
class BugShareBoard : public QWidget
{
    Q_OBJECT
public:
    explicit BugShareBoard(QWidget* parent = nullptr);
    void setIssues(const QList<BugShareIssue>& issues);
    // Marks the card of the open issue. An empty key marks none.
    void selectIssue(const QString& key);
    // Shows the avatar and nickname of an identity that was not loaded yet
    void updateAssignee(const QString& id);
signals:
    void issueClicked(const QString& key);
    void moveRequested(const QString& key, const QString& status);
private:
    class Column;
    class CardList;
    Column* addColumn(const QString& status);
    void cardPressed(CardList* list);
    static void showAssignee(QListWidgetItem* card, const QString& name);

    QHBoxLayout* mLayout = nullptr;
    QList<Column*> mColumns;
    QString mSelectedKey;
};
