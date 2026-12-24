/*******************************************************************************
 * BugShareBoard.cpp                                                           *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareBoard.h"
#include "BugShareAvatars.h"
#include "BugShareColors.h"
#include "BugShareLabels.h"
#include <QDrag>
#include <QDragEnterEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMimeData>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QTextLayout>
#include <QVBoxLayout>

namespace
{
    const char* const MIME_TYPE = "application/x-bugshare-issue";

    const int ROLE_KEY = Qt::UserRole;
    const int ROLE_TYPE = Qt::UserRole + 1;
    const int ROLE_LABELS = Qt::UserRole + 2;
    const int ROLE_ASSIGNEE_ID = Qt::UserRole + 3;
    const int ROLE_UNREAD = Qt::UserRole + 4;

    const int COLUMN_MIN_WIDTH = 140;
    const int CARD_MARGIN = 3; // Around the card
    const int CARD_PADDING = 10;
    const int ROW_SPACING = 6;
    const int TYPE_ICON_SIZE = 16;
    const int AVATAR_SIZE = 24;
    const int MAX_SUMMARY_LINES = 3;

    QColor columnColor(const QPalette& palette)
    {
        return BugShareColors::mix(palette, 8);
    }

    QStringList wrapSummary(const QString& summary, const QFont& font, int width)
    {
        QTextLayout layout(summary, font);
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        layout.setTextOption(option);
        layout.beginLayout();
        QStringList lines;
        for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine())
        {
            line.setLineWidth(qMax(1, width));
            if (lines.size() == MAX_SUMMARY_LINES - 1)
            {
                lines.append(QFontMetrics(font).elidedText(summary.mid(line.textStart()), Qt::ElideRight, width));
                break;
            }
            lines.append(summary.mid(line.textStart(), line.textLength()).trimmed());
        }
        layout.endLayout();
        return lines;
    }

    // Unread issues have a bold summary
    QFont summaryFont(QFont font, const QModelIndex& index)
    {
        font.setBold(index.data(ROLE_UNREAD).toBool());
        return font;
    }

    class CardDelegate : public QStyledItemDelegate
    {
    public:
        explicit CardDelegate(QListWidget* list) : QStyledItemDelegate(list), mList(list) {}

        QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
        {
            const int width = mList->viewport()->width();
            const QStringList lines = wrapSummary(index.data().toString(), summaryFont(option.font, index), width - 2 * (CARD_MARGIN + CARD_PADDING));
            int height = 2 * (CARD_MARGIN + CARD_PADDING) + lines.size() * QFontMetrics(option.font).lineSpacing() + ROW_SPACING + AVATAR_SIZE;
            if (!index.data(ROLE_LABELS).toStringList().isEmpty()) height += ROW_SPACING + BugShareLabels::tagHeight(option.font);
            return QSize(width, height);
        }

        void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
        {
            const bool selected = option.state & QStyle::State_Selected;
            const QRect card = option.rect.adjusted(CARD_MARGIN, CARD_MARGIN, -CARD_MARGIN, -CARD_MARGIN);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(selected ? QPen(option.palette.color(QPalette::Highlight), 2) : QPen(BugShareColors::mix(option.palette, 20)));
            painter->setBrush(option.palette.color(QPalette::Base));
            painter->drawRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);

            const QFontMetrics metrics(option.font);
            QRect row = card.adjusted(CARD_PADDING, CARD_PADDING, -CARD_PADDING, -CARD_PADDING);
            painter->setFont(summaryFont(option.font, index));
            painter->setPen(option.palette.color(QPalette::Text));
            row.setHeight(metrics.lineSpacing());
            for (const QString& line : wrapSummary(index.data().toString(), painter->font(), row.width()))
            {
                painter->drawText(row, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, line);
                row.translate(0, metrics.lineSpacing());
            }
            row.translate(0, ROW_SPACING);
            painter->setFont(option.font);

            const QStringList labels = index.data(ROLE_LABELS).toStringList();
            if (!labels.isEmpty())
            {
                row.setHeight(BugShareLabels::tagHeight(option.font));
                BugShareLabels::instance()->paint(painter, row, labels, option.font);
                row.translate(0, row.height() + ROW_SPACING);
            }

            row.setHeight(AVATAR_SIZE);
            const QRect avatar(row.right() + 1 - AVATAR_SIZE, row.top(), AVATAR_SIZE, AVATAR_SIZE);
            index.data(Qt::DecorationRole).value<QIcon>().paint(painter, avatar);
            const QString typeIcon = BugShareIssue::typeIconPath(index.data(ROLE_TYPE).toString());
            int left = row.left();
            if (!typeIcon.isEmpty())
            {
                QIcon(typeIcon).paint(painter, QRect(left, row.top() + (row.height() - TYPE_ICON_SIZE) / 2, TYPE_ICON_SIZE, TYPE_ICON_SIZE));
                left += TYPE_ICON_SIZE + ROW_SPACING;
            }
            const QRect keyRect(left, row.top(), avatar.left() - ROW_SPACING - left, row.height());
            painter->setPen(BugShareColors::mix(option.palette, 70));
            painter->drawText(keyRect, Qt::AlignLeft | Qt::AlignVCenter, metrics.elidedText(index.data(ROLE_KEY).toString(), Qt::ElideRight, keyRect.width()));
            painter->restore();
        }
    private:
        QListWidget* mList;
    };
}

class BugShareBoard::CardList : public QListWidget
{
public:
    CardList(const QString& status, BugShareBoard* board, QWidget* parent) : QListWidget(parent), mStatus(status), mBoard(board)
    {
        setFrameShape(QFrame::NoFrame);
        setItemDelegate(new CardDelegate(this));
        setResizeMode(QListView::Adjust); // The height of a card depends on the width
        setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setEditTriggers(QAbstractItemView::NoEditTriggers);
        setDragDropMode(QAbstractItemView::DragDrop);
    }

    bool isDropTarget() const { return mDropTarget; }

    QListWidgetItem* card(const QString& key) const
    {
        for (int i = 0; i < count(); ++i)
        {
            if (item(i)->data(ROLE_KEY).toString() == key) return item(i);
        }
        return nullptr;
    }
protected:
    void startDrag(Qt::DropActions) override
    {
        QListWidgetItem* dragged = currentItem();
        if (!dragged) return;
        const QString key = dragged->data(ROLE_KEY).toString();
        const QRect rect = visualItemRect(dragged) & viewport()->rect();
        QMimeData* data = new QMimeData;
        data->setData(MIME_TYPE, key.toUtf8());
        QDrag* drag = new QDrag(this);
        drag->setMimeData(data);
        drag->setPixmap(viewport()->grab(rect));
        drag->setHotSpot(viewport()->mapFromGlobal(QCursor::pos()) - rect.topLeft());
        mTargetStatus.clear();
        drag->exec(Qt::MoveAction);
        mBoard->selectIssue(mBoard->mSelectedKey);
        if (!mTargetStatus.isEmpty()) emit mBoard->moveRequested(key, mTargetStatus);
    }

    void dragEnterEvent(QDragEnterEvent* event) override
    {
        if (!source(event)) return event->ignore();
        setDropTarget(true);
        event->acceptProposedAction();
    }

    void dragMoveEvent(QDragMoveEvent* event) override
    {
        if (source(event)) event->acceptProposedAction(); else event->ignore();
    }

    void dragLeaveEvent(QDragLeaveEvent*) override
    {
        setDropTarget(false);
    }

    void dropEvent(QDropEvent* event) override
    {
        setDropTarget(false);
        CardList* from = source(event);
        if (!from) return event->ignore();
        // The other list reports the move after its drag has ended
        from->mTargetStatus = mStatus;
        event->acceptProposedAction();
    }

    void paintEvent(QPaintEvent* event) override
    {
        QPainter(viewport()).fillRect(viewport()->rect(), columnColor(palette()));
        QListWidget::paintEvent(event);
    }
private:
    // The list the card comes from, if it is another column of this board
    CardList* source(const QDropEvent* event) const
    {
        CardList* list = dynamic_cast<CardList*>(event->source());
        return list && list != this && list->mBoard == mBoard ? list : nullptr;
    }

    void setDropTarget(bool target)
    {
        mDropTarget = target;
        parentWidget()->update();
    }

    const QString mStatus;
    BugShareBoard* const mBoard;
    bool mDropTarget = false;
    QString mTargetStatus; // Where the card dragged from this list was dropped
};

class BugShareBoard::Column : public QWidget
{
public:
    Column(const QString& columnStatus, BugShareBoard* board, QWidget* parent) : QWidget(parent), status(columnStatus)
    {
        setMinimumWidth(COLUMN_MIN_WIDTH);
        mTitle = new QLabel(this);
        mTitle->setTextFormat(Qt::PlainText);
        QFont font = mTitle->font();
        font.setBold(true);
        mTitle->setFont(font);
        mTitle->setContentsMargins(6, 4, 6, 4);
        mTitle->setStyleSheet("background: transparent;"); // Shows the column color in every style
        cards = new CardList(status, board, this);
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(4, 4, 4, 4);
        layout->setSpacing(2);
        layout->addWidget(mTitle);
        layout->addWidget(cards, 1);
    }

    void updateTitle()
    {
        mTitle->setText(BugShareIssue::displayName(status).toUpper() + "  " + QString::number(cards->count()));
    }

    const QString status;
    CardList* cards = nullptr;
protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(cards->isDropTarget() ? QPen(cards->palette().color(QPalette::Highlight), 2) : QPen(BugShareColors::mix(cards->palette(), 16)));
        painter.setBrush(columnColor(cards->palette()));
        painter.drawRoundedRect(QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5), 5, 5);
    }
private:
    QLabel* mTitle = nullptr;
};

BugShareBoard::BugShareBoard(QWidget* parent) : QWidget(parent)
{
    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidgetResizable(true);
    QWidget* columns = new QWidget(scrollArea);
    mLayout = new QHBoxLayout(columns);
    mLayout->setContentsMargins(0, 0, 0, 0);
    mLayout->setSpacing(8);
    scrollArea->setWidget(columns);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(scrollArea);
    for (const QString& status : BugShareIssue::statuses()) addColumn(status);
}

BugShareBoard::Column* BugShareBoard::addColumn(const QString& status)
{
    Column* column = new Column(status, this, mLayout->parentWidget());
    CardList* cards = column->cards;
    connect(cards, &QListWidget::itemClicked, this, [this](QListWidgetItem* card) { emit issueClicked(card->data(ROLE_KEY).toString()); });
    connect(cards, &QListWidget::itemActivated, this, [this](QListWidgetItem* card) { emit issueClicked(card->data(ROLE_KEY).toString()); });
    connect(cards, &QListWidget::itemSelectionChanged, this, [this, cards]() { cardPressed(cards); });
    connect(BugShareLabels::instance(), &BugShareLabels::colorsChanged, cards->viewport(), static_cast<void (QWidget::*)()>(&QWidget::update));
    mLayout->addWidget(column, 1);
    mColumns.append(column);
    return column;
}

void BugShareBoard::setIssues(const QList<BugShareIssue>& issues)
{
    QList<int> positions;
    for (Column* column : mColumns)
    {
        const QSignalBlocker blocker(column->cards);
        positions.append(column->cards->verticalScrollBar()->value());
        column->cards->clear();
    }
    for (const BugShareIssue& issue : issues)
    {
        Column* column = nullptr;
        for (Column* candidate : mColumns)
        {
            if (candidate->status == issue.status) column = candidate;
        }
        // A status this version does not know gets its own column, so that no issue is missing
        if (!column) column = addColumn(issue.status);
        QListWidgetItem* card = new QListWidgetItem(issue.summary, column->cards);
        card->setData(ROLE_KEY, issue.key);
        card->setData(ROLE_TYPE, issue.type);
        card->setData(ROLE_LABELS, BugShareLabels::split(issue.labels));
        card->setData(ROLE_ASSIGNEE_ID, issue.assigneeId);
        card->setData(ROLE_UNREAD, issue.unread);
        showAssignee(card, issue.assigneeName());
    }
    for (int i = 0; i < mColumns.size(); ++i)
    {
        Column* column = mColumns[i];
        column->updateTitle();
        column->setVisible(column->cards->count() > 0 || BugShareIssue::statuses().contains(column->status));
        if (i >= positions.size()) continue;
        column->cards->doItemsLayout();
        column->cards->verticalScrollBar()->setValue(positions[i]);
    }
}

void BugShareBoard::selectIssue(const QString& key)
{
    mSelectedKey = key;
    for (Column* column : mColumns)
    {
        const QSignalBlocker blocker(column->cards);
        QListWidgetItem* card = key.isEmpty() ? nullptr : column->cards->card(key);
        column->cards->setCurrentItem(card);
        if (card) column->cards->scrollToItem(card); else column->cards->clearSelection();
        column->cards->viewport()->update();
    }
}

void BugShareBoard::updateAssignee(const QString& id)
{
    for (Column* column : mColumns)
    {
        for (int i = 0; i < column->cards->count(); ++i)
        {
            QListWidgetItem* card = column->cards->item(i);
            if (card->data(ROLE_ASSIGNEE_ID).toString() != id) continue;
            BugShareIssue issue;
            issue.assigneeId = id;
            showAssignee(card, issue.assigneeName());
        }
    }
}

// Only one card of the board is marked
void BugShareBoard::cardPressed(CardList* list)
{
    if (list->selectedItems().isEmpty()) return;
    for (Column* column : mColumns)
    {
        if (column->cards == list) continue;
        const QSignalBlocker blocker(column->cards);
        column->cards->clearSelection();
        column->cards->viewport()->update();
    }
}

void BugShareBoard::showAssignee(QListWidgetItem* card, const QString& name)
{
    card->setIcon(BugShareAvatars::instance()->icon(card->data(ROLE_ASSIGNEE_ID).toString()));
    const QString text = name.isEmpty() ? tr("Unassigned") : tr("Assignee: %1").arg(name);
    card->setToolTip("<p>" + card->text().toHtmlEscaped() + "</p><p>" + text.toHtmlEscaped() + "</p>");
}
