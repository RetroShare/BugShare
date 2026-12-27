/*******************************************************************************
 * BugShareAssigneeChooser.h                                                   *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#pragma once
#include <QComboBox>
#include <QList>
#include <retroshare/rsids.h>
#include <set>

class QFrame;
class QLineEdit;
class QListWidget;
class QListWidgetItem;

// Lets the user assign a bug to a GXS identity, with "Unassigned" as the default.
// Opens a short list with a search field, because users can have many contacts.
// GxsIdChooser is not used here because it only lists the user's own identities.
class BugShareAssigneeChooser : public QComboBox
{
    Q_OBJECT
public:
    explicit BugShareAssigneeChooser(QWidget* parent = nullptr);
    // In a project for a circle only its members can be chosen. Without members everybody can be chosen.
    void setCircleMembers(const std::set<RsGxsId>& members);
    // An empty id with a name is an assignee typed in an older version
    void setAssignee(const QString& id, const QString& name);
    QString assigneeId() const;
    QString assigneeName() const;
    // Fetches own identities and contacts in the background, keeping the selection
    void reload();
    void showPopup() override;
    void hidePopup() override;
protected:
    bool eventFilter(QObject* object, QEvent* event) override;
private slots:
    void filterPopup();
    void choose(QListWidgetItem* item);
    void updateAvatar(const QString& id);
private:
    struct Identity
    {
        QString id;
        QString name;
        bool own;
    };
    bool isAllowed(const QString& id) const;
    void setIdentities(QList<Identity> identities);
    void rebuild(const QString& id, const QString& name);
    void createPopup();
    void addAssignee(const QString& text, const QString& id, const QString& name);
    QList<Identity> mIdentities;
    std::set<RsGxsId> mCircleMembers;
    QFrame* mPopup = nullptr;
    QLineEdit* mSearch = nullptr;
    QListWidget* mList = nullptr;
};
