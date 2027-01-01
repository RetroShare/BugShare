/*******************************************************************************
 * BugShareIssueWindow.cpp                                                     *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#include "BugShareIssueWindow.h"
#include "BugShareActivityView.h"
#include "BugShareIssuePanel.h"
#include "BugShareSettings.h"
#include <QCloseEvent>
#include <QDialog>
#include <QIcon>
#include <QMessageBox>
#include <QScrollArea>
#include <QScrollBar>
#include <QSplitter>
#include <QVBoxLayout>

namespace
{
    const char* const GEOMETRY_SETTING = "bugshare/issueWindow";
    const char* const SPLITTER_SETTING = "bugshare/issueWindowSplitter";
}

BugShareIssueWindow::BugShareIssueWindow(const std::function<bool()>& save) : QWidget(nullptr, Qt::Window), mSave(save)
{
    setAttribute(Qt::WA_DeleteOnClose);
    // RetroShare must not quit with this window while its main window is only in the tray
    setAttribute(Qt::WA_QuitOnClose, false);
    setWindowIcon(QIcon(":/bugshare/gui/images/bugshare-logo.png"));

    // The details scroll in a low window
    QScrollArea* panelArea = new QScrollArea(this);
    panelArea->setFrameShape(QFrame::NoFrame);
    panelArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    panelArea->setWidgetResizable(true);
    mPanel = new BugShareIssuePanel(panelArea);
    mPanel->hideCloseButton();
    panelArea->setWidget(mPanel);
    panelArea->setMinimumWidth(mPanel->minimumSizeHint().width() + panelArea->verticalScrollBar()->sizeHint().width());
    mActivity = new BugShareActivityView(this);
    mActivity->setMinimumWidth(260);

    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(panelArea);
    splitter->addWidget(mActivity);
    // The details get most of the width, also when the window becomes wider
    splitter->setStretchFactor(0, 7);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes({630, 270});
    splitter->restoreState(BugShareSettings::settings().value(SPLITTER_SETTING).toByteArray());
    connect(splitter, &QSplitter::splitterMoved, splitter, [splitter]() { BugShareSettings::settings().setValue(SPLITTER_SETTING, splitter->saveState()); });
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(splitter);

    resize(920, 680);
    restoreGeometry(BugShareSettings::settings().value(GEOMETRY_SETTING).toByteArray());
}

BugShareIssuePanel* BugShareIssueWindow::panel() const
{
    return mPanel;
}

BugShareActivityView* BugShareIssueWindow::activityView() const
{
    return mActivity;
}

void BugShareIssueWindow::discard()
{
    mDiscard = true;
    for (QDialog* dialog : findChildren<QDialog*>())
    {
        if (!dialog->isVisible()) continue;
        // The function that shows the message box is still running and needs the window. Queued, so that it can end first.
        connect(dialog, &QObject::destroyed, this, &BugShareIssueWindow::discard, Qt::QueuedConnection);
        dialog->reject();
        return;
    }
    close();
}

bool BugShareIssueWindow::canClose()
{
    if (mPanel->isModified())
    {
        const QMessageBox::StandardButton answer = QMessageBox::question(this, tr("Unsaved changes"), tr("Save your changes to %1?").arg(mPanel->originalIssue().key),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
        if (answer == QMessageBox::Save ? !mSave() : answer != QMessageBox::Discard) return false;
    }
    if (!mActivity->hasUnsentText()) return true;
    return QMessageBox::question(this, tr("Unsent comment"), mActivity->isEditing() ? tr("Close the window without saving your comment?") : tr("Close the window without adding your comment?")) == QMessageBox::Yes;
}

void BugShareIssueWindow::closeEvent(QCloseEvent* event)
{
    if (!mDiscard && !canClose())
    {
        event->ignore();
        return;
    }
    BugShareSettings::settings().setValue(GEOMETRY_SETTING, saveGeometry());
    QWidget::closeEvent(event);
}

void BugShareIssueWindow::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::ActivationChange && isActiveWindow()) emit activated();
}
