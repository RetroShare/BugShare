/*******************************************************************************
 * BugShareTimeline.cpp                                                        *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareTimeline.h"
#include "BugShareColors.h"
#include "BugShareLabels.h"
#include "BugShareSettings.h"
#include <QAbstractScrollArea>
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QHelpEvent>
#include <QIcon>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QSet>
#include <QToolButton>
#include <QToolTip>
#include <QVBoxLayout>
#include <cmath>

namespace
{
    enum Scale { Weeks, Months, Quarters };

    const char* const SCALE_SETTING = "bugshare/timelineScale";
    const int ICON_SIZE = 16;
    const int ARROW_SIZE = 16;
    const int SPACING = 6;
    const int OPEN_END_WIDTH = 90; // Bars with only one date fade out over this width
    const int MIN_BAR_WIDTH = 8;
    const QColor TODAY_COLOR(0xf7, 0x94, 0x4d);
    const QColor PROGRESS_COLOR(0x1d, 0x7a, 0xfc);

    double dayWidth(Scale scale)
    {
        return scale == Weeks ? 20 : scale == Months ? 9 : 3;
    }

    // Length of the bar when an issue without dates is clicked
    int defaultDays(Scale scale)
    {
        return scale == Weeks ? 7 : scale == Months ? 14 : 30;
    }

    int marginDays(Scale scale)
    {
        return scale == Weeks ? 90 : scale == Months ? 365 : 1095;
    }

    QDate periodStart(Scale scale, const QDate& date)
    {
        switch (scale)
        {
        case Weeks: return date.addDays(-((date.dayOfWeek() - QLocale().firstDayOfWeek() + 7) % 7));
        case Months: return QDate(date.year(), date.month(), 1);
        case Quarters: break;
        }
        return QDate(date.year(), (date.month() - 1) / 3 * 3 + 1, 1);
    }

    QDate nextPeriod(Scale scale, const QDate& start)
    {
        return scale == Weeks ? start.addDays(7) : start.addMonths(scale == Months ? 1 : 3);
    }

    QString periodName(Scale scale, const QDate& start)
    {
        const QLocale locale;
        switch (scale)
        {
        case Weeks: return locale.toString(start, "d MMM yyyy");
        case Months: return locale.toString(start, "MMM yyyy").toUpper();
        case Quarters: break;
        }
        return (locale.toString(start, "MMM") + " - " + locale.toString(start.addMonths(2), "MMM yyyy")).toUpper();
    }

    QString dateText(const QDate& date)
    {
        return date.isValid() ? QLocale().toString(date, "d MMM yyyy") : BugShareTimeline::tr("not set");
    }

    QString datesText(const QDate& start, const QDate& due)
    {
        return BugShareTimeline::tr("Start: %1, due: %2").arg(dateText(start), dateText(due));
    }

    QColor epicColor(const QString& key)
    {
        // Epics created one after the other get different colors
        const QList<QColor>& palette = BugShareLabels::palette();
        return palette.at(key.section('-', -1).toInt() % palette.size());
    }

    QColor typeColor(const QString& type)
    {
        if (type == "Bug") return QColor(0xe2, 0x48, 0x3d);
        if (type == "Task") return QColor(0x3f, 0x9c, 0x4b);
        return QColor(0x2f, 0x7d, 0xe1);
    }
}

class BugShareTimeline::View : public QAbstractScrollArea
{
public:
    explicit View(BugShareTimeline* timeline) : QAbstractScrollArea(timeline), mTimeline(timeline)
    {
        const int scale = BugShareSettings::settings().value(SCALE_SETTING, Months).toInt();
        if (scale >= Weeks && scale <= Quarters) mScale = static_cast<Scale>(scale);
        setFrameShape(QFrame::NoFrame);
        setFocusPolicy(Qt::StrongFocus);
        viewport()->setMouseTracking(true);
        setMinimumWidth(360);
        updateRange();
    }

    Scale scale() const { return mScale; }

    void setScale(Scale scale)
    {
        const int middle = nameWidth() + chartWidth() / 2;
        const QDate date = dateAt(middle);
        cancelDrag();
        mScale = scale;
        BugShareSettings::settings().setValue(SCALE_SETTING, scale);
        updateRange();
        scrollTo(date, chartWidth() / 2);
    }

    void setIssues(const QList<BugShareIssue>& issues, const QStringList& found)
    {
        const QDate left = dateAt(nameWidth());
        const int offset = xOf(left) - nameWidth();
        cancelDrag();
        mIssues = issues;
        mFound = QSet<QString>(found.begin(), found.end());
        rebuild();
        scrollTo(left, offset);
    }

    void selectIssue(const QString& key)
    {
        if (key != mSelectedKey)
        {
            mSelectedKey = key;
            const int row = rowOf(key);
            if (row >= 0)
            {
                const int top = row * rowHeight();
                QScrollBar* bar = verticalScrollBar();
                if (top < bar->value()) bar->setValue(top);
                else if (top + rowHeight() > bar->value() + bar->pageStep()) bar->setValue(top + rowHeight() - bar->pageStep());
            }
        }
        viewport()->update();
    }

    void showToday()
    {
        scrollTo(QDate::currentDate(), chartWidth() / 4);
        // The size is only known when the page is visible
        mShowTodayLater = !isVisible();
    }
protected:
    void showEvent(QShowEvent* event) override
    {
        QAbstractScrollArea::showEvent(event);
        updateScrollBars();
        if (mShowTodayLater) showToday();
    }

    void resizeEvent(QResizeEvent*) override
    {
        updateScrollBars();
    }

    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(viewport());
        painter.setRenderHint(QPainter::Antialiasing);
        const QRect area = viewport()->rect();
        const QColor lineColor = BugShareColors::mix(palette(), 18);
        const QColor headerColor = BugShareColors::mix(palette(), 7);
        const int names = nameWidth();
        const int header = headerHeight();
        const QDate today = QDate::currentDate();
        painter.fillRect(area, palette().color(QPalette::Base));
        for (int row = 0; row < mRows.size(); ++row)
        {
            const QRect rect = rowRect(row);
            if (row % 2) painter.fillRect(rect, BugShareColors::mix(palette(), 3));
            if (!mSelectedKey.isEmpty() && mRows[row].issue.key == mSelectedKey)
            {
                QColor highlight = palette().color(QPalette::Highlight);
                highlight.setAlpha(50);
                painter.fillRect(rect, highlight);
            }
        }

        // Calendar
        painter.setClipRect(names, 0, area.width() - names, area.height());
        painter.fillRect(names, 0, area.width() - names, header, headerColor);
        for (QDate start = periodStart(mScale, dateAt(names)); xOf(start) < area.width(); start = nextPeriod(mScale, start))
        {
            const QDate next = nextPeriod(mScale, start);
            const QRect period(xOf(start), 0, xOf(next) - xOf(start), area.height());
            if (start <= today && today < next)
            {
                QColor shade = palette().color(QPalette::Text);
                shade.setAlpha(15);
                painter.fillRect(period, shade);
            }
            painter.fillRect(period.left(), 0, 1, area.height(), lineColor);
            painter.setPen(BugShareColors::mix(palette(), 75));
            painter.drawText(QRect(period.left(), 0, period.width(), header), Qt::AlignCenter, periodName(mScale, start));
        }

        painter.setClipRect(names, header, area.width() - names, area.height() - header);
        for (int row = 0; row < mRows.size(); ++row) paintBar(painter, row);

        const int todayX = xOf(today);
        painter.fillRect(todayX, header, 2, area.height() - header, TODAY_COLOR);
        painter.setPen(Qt::NoPen);
        painter.setBrush(TODAY_COLOR);
        painter.drawPolygon(QPolygon({QPoint(todayX - 5, header), QPoint(todayX + 7, header), QPoint(todayX + 1, header + 8)}));

        // Issues
        painter.setClipRect(0, header, names, area.height() - header);
        for (int row = 0; row < mRows.size(); ++row) paintName(painter, row);
        painter.setClipping(false);
        painter.fillRect(0, 0, names, header, headerColor);
        painter.fillRect(0, header - 1, area.width(), 1, lineColor);
        painter.fillRect(names - 1, 0, 1, area.height(), lineColor);
        if (mRows.isEmpty())
        {
            painter.setPen(BugShareColors::mix(palette(), 60));
            painter.drawText(QRect(0, header, names, rowHeight()), Qt::AlignCenter, BugShareTimeline::tr("No issues to show"));
        }
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        const int index = event->button() == Qt::LeftButton && mDragMode == NoDrag ? rowAt(event->pos()) : -1;
        if (index < 0) return;
        const Row& row = mRows[index];
        if (event->x() < nameWidth())
        {
            if (row.expandable && (row.issue.key.isEmpty() || event->x() < SPACING + ARROW_SIZE + SPACING / 2)) toggle(row.issue.key);
            else if (!row.issue.key.isEmpty()) emit mTimeline->issueClicked(row.issue.key);
            return;
        }
        if (row.issue.key.isEmpty()) return;

        mDragMode = dragModeAt(row, event->pos());
        mDragKey = row.issue.key;
        mDragStart = row.issue.startDate;
        mDragDue = row.issue.dueDate;
        mDragPress = event->pos();
        mDragging = false;
        if (mDragMode == CreateBar)
        {
            mDragStart = dateAt(event->x());
            mDragDue = mDragStart.addDays(defaultDays(mScale) - 1);
        }
        viewport()->update();
    }

    void mouseDoubleClickEvent(QMouseEvent* event) override
    {
        mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        mHover = event->pos();
        if (mDragMode == NoDrag)
        {
            updateCursor();
            viewport()->update();
            return;
        }
        if (!mDragging && qAbs(event->x() - mDragPress.x()) < 4) return;
        const int row = rowOf(mDragKey);
        if (row < 0 || mDragMode == ClickOnly) return;
        mDragging = true;
        const BugShareIssue& issue = mRows[row].issue;
        const QDate date = dateAt(event->x());
        switch (mDragMode)
        {
        case MoveBar:
        {
            const int days = qRound((event->x() - mDragPress.x()) / dayWidth(mScale));
            if (issue.startDate.isValid()) mDragStart = issue.startDate.addDays(days);
            if (issue.dueDate.isValid()) mDragDue = issue.dueDate.addDays(days);
            break;
        }
        case ChangeStart: mDragStart = issue.dueDate.isValid() ? qMin(date, issue.dueDate) : date; break;
        case ChangeDue: mDragDue = issue.startDate.isValid() ? qMax(date, issue.startDate) : date; break;
        case CreateBar:
        {
            const QDate pressed = dateAt(mDragPress.x());
            mDragStart = qMin(pressed, date);
            mDragDue = qMax(pressed, date);
            break;
        }
        case NoDrag:
        case ClickOnly: break;
        }
        viewport()->update();
    }

    void mouseReleaseEvent(QMouseEvent* event) override
    {
        if (event->button() != Qt::LeftButton || mDragMode == NoDrag) return;
        const int row = rowOf(mDragKey);
        const bool clicked = !mDragging && mDragMode != CreateBar;
        const QString key = mDragKey;
        const QDate start = mDragStart;
        const QDate due = mDragDue;
        cancelDrag();
        if (row < 0) return;
        const BugShareIssue& issue = mRows[row].issue;
        if (clicked) emit mTimeline->issueClicked(key);
        else if (start != issue.startDate || due != issue.dueDate) emit mTimeline->datesChanged(key, start, due);
    }

    void leaveEvent(QEvent*) override
    {
        mHover = QPoint(-1, -1);
        viewport()->update();
    }

    void keyPressEvent(QKeyEvent* event) override
    {
        const int step = event->key() == Qt::Key_Up ? -1 : event->key() == Qt::Key_Down ? 1 : 0;
        if (event->key() == Qt::Key_Escape && mDragMode != NoDrag)
        {
            cancelDrag();
            return;
        }
        if (step == 0) return QAbstractScrollArea::keyPressEvent(event);
        const int current = rowOf(mSelectedKey);
        int row = current < 0 ? (step > 0 ? 0 : mRows.size() - 1) : current + step;
        while (row >= 0 && row < mRows.size() && mRows[row].issue.key.isEmpty()) row += step;
        if (row >= 0 && row < mRows.size()) emit mTimeline->issueClicked(mRows[row].issue.key);
    }

    bool viewportEvent(QEvent* event) override
    {
        if (event->type() != QEvent::ToolTip) return QAbstractScrollArea::viewportEvent(event);
        const QHelpEvent* help = static_cast<QHelpEvent*>(event);
        const int index = rowAt(help->pos());
        QString text;
        if (index >= 0 && mDragMode == NoDrag && !mRows[index].issue.key.isEmpty())
        {
            const Row& row = mRows[index];
            QStringList lines = {row.issue.key + "  " + row.issue.summary, BugShareIssue::displayName(row.issue.status)};
            if (row.derived) lines.append(BugShareTimeline::tr("Dates of its issues: %1 to %2").arg(dateText(row.start), dateText(row.due)));
            else lines.append(datesText(row.start, row.due));
            if (row.total > 0) lines.append(BugShareTimeline::tr("%1 of %2 issues done").arg(row.done).arg(row.total));
            for (const QString& line : lines) text += "<p>" + line.toHtmlEscaped() + "</p>";
        }
        QToolTip::showText(help->globalPos(), text, viewport());
        return true;
    }
private:
    struct Row
    {
        BugShareIssue issue; // Without a key for the heading above the issues without an epic
        QString title;
        QDate start;
        QDate due;
        bool derived = false; // The dates are those of the issues of the epic
        bool child = false;
        bool expandable = false;
        int done = 0;
        int total = 0;
        QColor color;
    };
    enum DragMode { NoDrag, ClickOnly, MoveBar, ChangeStart, ChangeDue, CreateBar };

    int headerHeight() const { return fontMetrics().height() + 18; }
    int rowHeight() const { return qMax(38, fontMetrics().height() + 20); }
    int nameWidth() const { return qBound(170, viewport()->width() * 35 / 100, 340); }
    int chartWidth() const { return qMax(0, viewport()->width() - nameWidth()); }
    int xOf(const QDate& date) const { return nameWidth() + qRound(mFirst.daysTo(date) * dayWidth(mScale)) - horizontalScrollBar()->value(); }
    QDate dateAt(int x) const { return mFirst.addDays(static_cast<qint64>(std::floor((x - nameWidth() + horizontalScrollBar()->value()) / dayWidth(mScale)))); }
    QRect rowRect(int row) const { return QRect(0, headerHeight() + row * rowHeight() - verticalScrollBar()->value(), viewport()->width(), rowHeight()); }

    int rowAt(const QPoint& position) const
    {
        if (position.x() < 0 || position.y() < headerHeight()) return -1;
        const int row = (position.y() - headerHeight() + verticalScrollBar()->value()) / rowHeight();
        return row < mRows.size() ? row : -1;
    }

    int rowOf(const QString& key) const
    {
        for (int row = 0; row < mRows.size() && !key.isEmpty(); ++row)
        {
            if (mRows[row].issue.key == key) return row;
        }
        return -1;
    }

    void scrollTo(const QDate& date, int offset)
    {
        horizontalScrollBar()->setValue(qRound(mFirst.daysTo(date) * dayWidth(mScale)) - offset);
    }

    void toggle(const QString& key)
    {
        if (!mCollapsed.remove(key)) mCollapsed.insert(key);
        rebuild();
    }

    void cancelDrag()
    {
        mDragMode = NoDrag;
        mDragKey.clear();
        mDragging = false;
        viewport()->update();
    }

    void rebuild()
    {
        mRows.clear();
        QSet<QString> epicKeys;
        for (const BugShareIssue& issue : mIssues)
        {
            if (issue.isEpic()) epicKeys.insert(issue.key);
        }
        for (const BugShareIssue& epic : mIssues)
        {
            if (!epic.isEpic()) continue;
            Row row = issueRow(epic, epicColor(epic.key));
            QList<Row> children;
            QDate start;
            QDate due;
            for (const BugShareIssue& issue : mIssues)
            {
                if (issue.isEpic() || issue.epicKey != epic.key) continue;
                ++row.total;
                if (issue.status == BugShareIssue::statuses().last()) ++row.done;
                for (const QDate& date : {issue.startDate, issue.dueDate})
                {
                    if (!date.isValid()) continue;
                    if (!start.isValid() || date < start) start = date;
                    if (!due.isValid() || date > due) due = date;
                }
                if (!mFound.contains(issue.key)) continue;
                children.append(issueRow(issue, row.color));
                children.last().child = true;
            }
            if (children.isEmpty() && !mFound.contains(epic.key)) continue;
            if (!row.start.isValid() && !row.due.isValid() && start.isValid())
            {
                row.start = start;
                row.due = due;
                row.derived = true;
            }
            row.expandable = !children.isEmpty();
            mRows.append(row);
            if (!mCollapsed.contains(epic.key)) mRows.append(children);
        }

        QList<Row> others;
        for (const BugShareIssue& issue : mIssues)
        {
            if (issue.isEpic() || epicKeys.contains(issue.epicKey) || !mFound.contains(issue.key)) continue;
            others.append(issueRow(issue, typeColor(issue.type)));
            others.last().child = !epicKeys.isEmpty();
        }
        if (!others.isEmpty() && !epicKeys.isEmpty())
        {
            Row heading;
            heading.title = BugShareTimeline::tr("Issues without epic (%1)").arg(others.size());
            heading.expandable = true;
            mRows.append(heading);
        }
        if (epicKeys.isEmpty() || !mCollapsed.contains(QString())) mRows.append(others);
        updateRange();
    }

    static Row issueRow(const BugShareIssue& issue, const QColor& color)
    {
        Row row;
        row.issue = issue;
        row.title = issue.summary;
        row.start = issue.startDate;
        row.due = issue.dueDate;
        row.color = color;
        return row;
    }

    // The calendar reaches from well before the first date to well after the last one
    void updateRange()
    {
        QDate first = QDate::currentDate();
        QDate last = first;
        for (const BugShareIssue& issue : mIssues)
        {
            for (const QDate& date : {issue.startDate, issue.dueDate})
            {
                if (!date.isValid()) continue;
                first = qMin(first, date);
                last = qMax(last, date);
            }
        }
        mFirst = periodStart(mScale, first.addDays(-marginDays(mScale)));
        mLast = last.addDays(marginDays(mScale));
        updateScrollBars();
        viewport()->update();
    }

    void updateScrollBars()
    {
        const int width = qRound(mFirst.daysTo(mLast) * dayWidth(mScale));
        horizontalScrollBar()->setRange(0, qMax(0, width - chartWidth()));
        horizontalScrollBar()->setPageStep(chartWidth());
        horizontalScrollBar()->setSingleStep(40);
        const int height = viewport()->height() - headerHeight();
        verticalScrollBar()->setRange(0, qMax(0, mRows.size() * rowHeight() - height));
        verticalScrollBar()->setPageStep(height);
        verticalScrollBar()->setSingleStep(rowHeight() / 2);
    }

    QRect barRect(int row, const QDate& start, const QDate& due) const
    {
        if (!start.isValid() && !due.isValid()) return QRect();
        const int left = start.isValid() ? xOf(start) : xOf(due.addDays(1)) - OPEN_END_WIDTH;
        const int right = due.isValid() ? xOf(due.addDays(1)) : left + OPEN_END_WIDTH;
        const QRect rect = rowRect(row);
        const int height = 22;
        return QRect(left, rect.top() + (rect.height() - height) / 2, qMax(MIN_BAR_WIDTH, right - left), height);
    }

    DragMode dragModeAt(const Row& row, const QPoint& position) const
    {
        if (!row.start.isValid() && !row.due.isValid()) return CreateBar;
        const QRect bar = barRect(0, row.start, row.due);
        if (row.derived || position.x() < bar.left() || position.x() > bar.right()) return ClickOnly;
        const int edge = qMin(7, bar.width() / 3);
        if (position.x() < bar.left() + edge) return ChangeStart;
        if (position.x() > bar.right() - edge) return ChangeDue;
        return MoveBar;
    }

    void updateCursor()
    {
        const int row = mHover.x() >= nameWidth() ? rowAt(mHover) : -1;
        const DragMode mode = row >= 0 && !mRows[row].issue.key.isEmpty() ? dragModeAt(mRows[row], mHover) : NoDrag;
        viewport()->setCursor(mode == ChangeStart || mode == ChangeDue ? Qt::SizeHorCursor : mode == NoDrag ? Qt::ArrowCursor : Qt::PointingHandCursor);
    }

    void paintBar(QPainter& painter, int index) const
    {
        const Row& row = mRows[index];
        if (row.issue.key.isEmpty()) return;
        const bool dragged = mDragMode != NoDrag && row.issue.key == mDragKey && (mDragging || mDragMode == CreateBar);
        const QDate start = dragged ? mDragStart : row.start;
        const QDate due = dragged ? mDragDue : row.due;
        const QRect bar = barRect(index, start, due);
        if (bar.isNull())
        {
            // Shows where a click puts the bar
            if (mDragMode != NoDrag || mHover.x() < nameWidth() || rowAt(mHover) != index) return;
            const QDate date = dateAt(mHover.x());
            painter.setPen(QPen(BugShareColors::mix(palette(), 50), 1, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(QRectF(barRect(index, date, date.addDays(defaultDays(mScale) - 1))).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
            return;
        }

        QColor color = row.color;
        if (row.derived) color.setAlpha(110);
        QBrush brush(color);
        if (!start.isValid() || !due.isValid())
        {
            QColor clear = color;
            clear.setAlpha(0);
            QLinearGradient gradient(bar.topLeft(), bar.topRight());
            gradient.setColorAt(start.isValid() ? 0.4 : 0.6, color);
            gradient.setColorAt(start.isValid() ? 1 : 0, clear);
            brush = gradient;
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(brush);
        painter.drawRoundedRect(bar, 3, 3);
        if (!dragged) return;
        painter.setPen(palette().color(QPalette::Text));
        painter.drawText(QRect(bar.right() + SPACING, bar.top(), 400, bar.height()), Qt::AlignLeft | Qt::AlignVCenter, datesText(start, due));
    }

    void paintName(QPainter& painter, int index) const
    {
        const Row& row = mRows[index];
        const QRect rect = rowRect(index).intersected(QRect(0, -rowHeight(), nameWidth(), viewport()->height() + 2 * rowHeight()));
        const int middle = rect.top() + rect.height() / 2;
        int x = SPACING;
        if (row.expandable)
        {
            const QPointF center(x + ARROW_SIZE / 2, middle);
            const bool open = !mCollapsed.contains(row.issue.key);
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(palette().color(QPalette::Text), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.drawPolyline(open ? QPolygonF({center + QPointF(-4, -2), center + QPointF(0, 2), center + QPointF(4, -2)})
                                      : QPolygonF({center + QPointF(-2, -4), center + QPointF(2, 0), center + QPointF(-2, 4)}));
        }
        x += ARROW_SIZE + SPACING + (row.child ? ARROW_SIZE : 0);

        QFont font = painter.font();
        font.setBold(row.issue.unread);
        painter.setFont(font);
        const QFontMetrics metrics = painter.fontMetrics();
        const auto text = [&](const QString& value, const QColor& color)
        {
            const int width = qMax(0, rect.right() - SPACING - x);
            painter.setPen(color);
            painter.drawText(QRect(x, rect.top(), width, rect.height()), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, metrics.elidedText(value, Qt::ElideRight, width));
        };
        if (!row.issue.key.isEmpty())
        {
            const QString icon = BugShareIssue::typeIconPath(row.issue.type);
            if (!icon.isEmpty()) QIcon(icon).paint(&painter, QRect(x, middle - ICON_SIZE / 2, ICON_SIZE, ICON_SIZE));
            x += ICON_SIZE + SPACING;
            text(row.issue.key, BugShareColors::mix(palette(), 60));
            const int progressX = x;
            x += metrics.boundingRect(row.issue.key).width() + 2 * SPACING;
            if (row.total > 0)
            {
                const QRect track(progressX, rect.bottom() - 6, rect.right() - 2 * SPACING - progressX, 3);
                painter.fillRect(track, BugShareColors::mix(palette(), 18));
                painter.fillRect(QRect(track.topLeft(), QSize(track.width() * row.done / row.total, track.height())), PROGRESS_COLOR);
            }
        }
        text(row.title, palette().color(QPalette::Text));
        font.setBold(false);
        painter.setFont(font);
    }

    BugShareTimeline* const mTimeline;
    Scale mScale = Months;
    QList<BugShareIssue> mIssues;
    QSet<QString> mFound;
    QSet<QString> mCollapsed; // Keys of closed epics, and an empty key for the issues without an epic
    QList<Row> mRows;
    QDate mFirst; // First day of the calendar
    QDate mLast;
    QString mSelectedKey;
    bool mShowTodayLater = true;
    QPoint mHover = QPoint(-1, -1);

    DragMode mDragMode = NoDrag;
    bool mDragging = false; // The mouse has moved far enough
    QString mDragKey;
    QPoint mDragPress;
    QDate mDragStart;
    QDate mDragDue;
};

BugShareTimeline::BugShareTimeline(QWidget* parent) : QWidget(parent), mView(new View(this))
{
    QLabel* hint = new QLabel(tr("Click an empty row to set dates. Drag a bar or its ends to change them."), this);
    hint->setWordWrap(true);
    QToolButton* todayButton = new QToolButton(this);
    todayButton->setText(tr("Today"));
    connect(todayButton, &QToolButton::clicked, this, &BugShareTimeline::showToday);
    QHBoxLayout* controls = new QHBoxLayout;
    controls->addWidget(hint, 1);
    controls->addWidget(todayButton);
    controls->addSpacing(8);

    QButtonGroup* scales = new QButtonGroup(this);
    const QList<QPair<Scale, QString>> names = {{Weeks, tr("Weeks")}, {Months, tr("Months")}, {Quarters, tr("Quarters")}};
    for (const QPair<Scale, QString>& name : names)
    {
        QToolButton* button = new QToolButton(this);
        button->setText(name.second);
        button->setCheckable(true);
        button->setChecked(name.first == mView->scale());
        scales->addButton(button);
        controls->addWidget(button);
        const Scale scale = name.first;
        connect(button, &QToolButton::clicked, this, [this, scale]() { mView->setScale(scale); });
    }

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(mView, 1);
    layout->addLayout(controls);
}

void BugShareTimeline::setIssues(const QList<BugShareIssue>& issues, const QStringList& found)
{
    mView->setIssues(issues, found);
}

void BugShareTimeline::selectIssue(const QString& key)
{
    mView->selectIssue(key);
}

void BugShareTimeline::showToday()
{
    mView->showToday();
}
