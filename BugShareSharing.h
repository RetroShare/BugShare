/*******************************************************************************
 * BugShareSharing.h                                                           *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                    *
 *******************************************************************************/
#pragma once
#include <QList>
#include <map>
#include <string>
#include <vector>
#include "BugShareIssue.h"
#include "interface/rsBugShare.h"

// Converts issues to the bugs that are exchanged through GXS and back.
// A new issue is a message with all fields. Every later change is a reply with the changed fields, and a comment is a reply with its text.
// An edited comment is one more reply with the new text, because a message cannot be changed or removed from the network.
namespace BugShareSharing
{
    // Fields for a new issue. epicId is the message ID of its epic.
    std::map<std::string, std::string> newFields(const BugShareIssue& issue, const QString& epicId);
    // Fields that differ, empty if there are none
    std::map<std::string, std::string> changedFields(const BugShareIssue& before, const BugShareIssue& after, const QString& epicId);
    // Bytes that can still be added to the issue, for example to its description. Negative if it is too large for one message of RetroShare.
    int remainingBytes(const BugShareIssue& issue);
    // True if the change makes an issue too large. An issue that was too large before can still get shorter or get another status.
    bool isTooLarge(const BugShareIssue& before, const BugShareIssue& after);
    // Hides the issue for everyone, or shows it again
    std::map<std::string, std::string> hiddenFields(const BugShareIssue& issue, bool hidden);
    std::map<std::string, std::string> commentFields(const BugShareActivity& comment);
    // comment has the new text already
    std::map<std::string, std::string> editedCommentFields(const BugShareActivity& comment);

    // Issues of one project, also the hidden ones, but without changes their author was not allowed to make.
    // Everybody can comment, but only edit the own comments.
    QList<BugShareIssue> issues(const rsbugshare::BugShareProject& project, const std::vector<rsbugshare::BugShareBug>& bugs);
    // Highest number in the keys of a project, with those of the hidden issues
    int lastNumber(const rsbugshare::BugShareProject& project, const std::vector<rsbugshare::BugShareBug>& bugs);
}
