/*******************************************************************************
 * BugShareCommitGraph.cpp                                                     *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareCommitGraph.h"
#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QSet>
#include <QStyle>

namespace
{
    const int LANE_WIDTH = 16;
    const int MARGIN = 4;
    const int MAX_FITTED_LANES = 8;

    QColor laneColor(int index)
    {
        static const QList<QColor> colors = {QColor(0x15, 0xa0, 0xbf), QColor(0x06, 0x69, 0xf7), QColor(0x8e, 0x00, 0xc2), QColor(0xc5, 0x17, 0xb6), QColor(0xd9, 0x01, 0x71),
            QColor(0xcd, 0x01, 0x01), QColor(0xf2, 0x5d, 0x2e), QColor(0xf2, 0xca, 0x33), QColor(0x7b, 0xd9, 0x38), QColor(0x2e, 0xce, 0x9d)};
        return colors[index % colors.size()];
    }
}

BugShareCommitGraph::BugShareCommitGraph(QObject* parent) : QStyledItemDelegate(parent)
{
}

// A branch keeps its lane, and free lanes are used again
void BugShareCommitGraph::setCommits(const QList<BugShareRepositories::Commit>& commits)
{
    struct Lane
    {
        QString next; // Commit that the lane leads to, empty if the lane is free
        int color;
    };
    mRows.clear();
    mLaneCount = 0;
    QSet<QString> listed;
    for (const BugShareRepositories::Commit& commit : commits) listed.insert(commit.hash);
    QList<Lane> lanes;
    int nextColor = 0;
    const auto freeLane = [&lanes]()
    {
        for (int i = 0; i < lanes.size(); ++i)
        {
            if (lanes[i].next.isEmpty()) return i;
        }
        lanes.append({QString(), 0});
        return static_cast<int>(lanes.size()) - 1;
    };

    for (const BugShareRepositories::Commit& commit : commits)
    {
        Row row;
        QList<int> children;
        for (int i = 0; i < lanes.size(); ++i)
        {
            if (lanes[i].next == commit.hash) children.append(i);
            else if (!lanes[i].next.isEmpty()) row.passing.append({i, i, lanes[i].color});
        }
        if (children.isEmpty())
        {
            row.lane = freeLane(); // The newest commit of a branch
            lanes[row.lane].color = nextColor++;
        }
        else row.lane = children.first();
        row.color = lanes[row.lane].color;
        for (const int child : children)
        {
            row.incoming.append({child, row.lane, lanes[child].color});
            lanes[child].next.clear();
        }

        QList<int> ending; // Lanes to commits that are not in the list end below this row
        for (int parent = 0; parent < commit.parents.size(); ++parent)
        {
            const QString& hash = commit.parents[parent];
            int target = -1;
            for (int i = 0; i < lanes.size() && target < 0; ++i)
            {
                if (lanes[i].next == hash) target = i;
            }
            if (target < 0 && parent == 0) target = row.lane; // Its line has ended here
            else if (target < 0)
            {
                target = freeLane(); // A merged branch
                lanes[target].color = nextColor++;
            }
            lanes[target].next = hash;
            row.outgoing.append({row.lane, target, lanes[target].color});
            if (!listed.contains(hash)) ending.append(target);
        }
        mLaneCount = qMax(mLaneCount, static_cast<int>(lanes.size()));
        for (const int lane : ending) lanes[lane].next.clear();
        while (!lanes.isEmpty() && lanes.last().next.isEmpty()) lanes.removeLast();
        mRows.append(row);
    }
}

int BugShareCommitGraph::preferredWidth() const
{
    return 2 * MARGIN + qBound(1, mLaneCount, MAX_FITTED_LANES) * LANE_WIDTH;
}

void BugShareCommitGraph::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyledItemDelegate::paint(painter, option, index); // Background and selection, the cell has no text
    if (index.row() >= mRows.size()) return;
    const Row& row = mRows[index.row()];
    const QRect rect = option.rect;
    const qreal top = rect.top();
    const qreal bottom = rect.bottom() + 1;
    const qreal middle = rect.top() + rect.height() / 2.0;
    const auto x = [&rect](int lane) { return rect.left() + MARGIN + LANE_WIDTH / 2.0 + lane * LANE_WIDTH; };
    const auto draw = [painter](const QPainterPath& path, int color)
    {
        painter->setPen(QPen(laneColor(color), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->drawPath(path);
    };

    painter->save();
    painter->setClipRect(rect);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(Qt::NoBrush);
    for (const Line& line : row.passing)
    {
        QPainterPath path(QPointF(x(line.from), top));
        path.lineTo(x(line.to), bottom);
        draw(path, line.color);
    }
    // The lines to other lanes are curves
    for (const Line& line : row.incoming)
    {
        QPainterPath path(QPointF(x(line.from), top));
        path.quadTo(x(line.from), middle, x(line.to), middle);
        draw(path, line.color);
    }
    for (const Line& line : row.outgoing)
    {
        QPainterPath path(QPointF(x(line.from), middle));
        path.quadTo(x(line.to), middle, x(line.to), bottom);
        draw(path, line.color);
    }
    // A merge is smaller
    const qreal radius = row.outgoing.size() > 1 ? 4 : 5.5;
    painter->setPen(QPen(option.palette.color(QPalette::Base), 1.5));
    painter->setBrush(laneColor(row.color));
    painter->drawEllipse(QPointF(x(row.lane), middle), radius, radius);
    painter->restore();
}
