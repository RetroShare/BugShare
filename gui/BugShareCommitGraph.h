/*******************************************************************************
 * BugShareCommitGraph.h                                                       *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QList>
#include <QStyledItemDelegate>
#include "BugShareRepositories.h"

// Draws the branches and merges beside the commits, in the same way as the graph of RetroGit
class BugShareCommitGraph : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit BugShareCommitGraph(QObject* parent = nullptr);
    // One row per commit. Every commit must come before its parents.
    void setCommits(const QList<BugShareRepositories::Commit>& commits);
    // Shows all lanes, up to a limit
    int preferredWidth() const;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
private:
    struct Line
    {
        int from; // Lane at the top of the row, or of the commit
        int to;   // Lane of the commit, or at the bottom of the row
        int color;
    };
    struct Row
    {
        int lane = 0;
        int color = 0;
        QList<Line> passing;  // Other branches
        QList<Line> incoming; // From the children above
        QList<Line> outgoing; // To the parents below
    };
    QList<Row> mRows;
    int mLaneCount = 0;
};
