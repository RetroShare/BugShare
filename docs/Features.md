# BugShare features

[Back to the README](../README.md)

## Projects

- Create and edit projects with a name, key, description, owner and message distribution.
- See the number of new and changed issues on the BugShare button and beside every project. These issues are bold until they are opened or all are marked as read.

## Issues

- Choose the type of an issue: Bug, Feature, Task or Epic, each with a colored icon.
- Set the summary, description, status, priority, severity, assignee, labels, start date, due date and epic.
- See below the description how much you can still write. RetroShare does not send messages above 199,000 bytes, so a longer issue can not be saved.
- Assign an issue to one of your own identities or a contact, found by name or ID, or leave it unassigned.
- Add labels as colored tags. You can change the color of every label.
- Open an issue beside the Issues list or the Board to edit it, change its status, if it is shared, hide it for everyone. A right click in the Issues list opens it in a window of its own.

### Issues list

- Search by key, summary, status, labels, description, assignee and reporter.
- Click a column to sort the list, and drag a column to move it. BugShare remembers the sorting, the order and the widths.
- Show or hide the optional columns in the *Columns* menu: Reporter, Created date, Updated date and Due date.
- Turn on *Show hidden issues* in the settings (the gear button beside the BugShare title) to see the issues that were hidden for everyone, in grey. Right-click or open a hidden issue to unhide it.
- Change the color of every status with *Status colors* in the same menu.

### Board

The Board shows the issues as cards. Drag them between To do, In progress, In review and Done.

### Timeline

Plan in weeks, months or quarters. Drag a bar to change its dates, and see the progress of every epic.

## Comments and history

- Comment on the open issue below the list, in an area with a movable border.
- The *History* shows who changed what and when.
- You can edit your own comments later. Everybody sees that they were edited.
- A bar at the bottom tells who commented on, assigned or changed an issue since your last visit. Click a key to open the issue.

## Sharing

A new project stays on your computer until you share it. Choose the *Message distribution* when you create or edit the project:

| Message distribution | Who can receive the project |
| --- | --- |
| Not shared | Only you |
| Public | Friends and their friends |
| Restricted to Circle | The members of the circle |
| Restricted node group | The friend nodes of the group |

Sharing a project cannot be undone. The owner can change who receives it later, but everybody keeps what they have received already. The owner can also choose another of their own identities as the owner.

In a project for a circle, the owner, the reporters and the assignees must be members of the circle.

### Who can do what

| Action | Project owner | Reporter | Assignee | Other subscribers |
| --- | --- | --- | --- | --- |
| Report issues | Yes | Yes | Yes | Yes |
| Comment | Yes | Yes | Yes | Yes |
| Change an issue | Yes | Yes | Yes | No |
| Hide and unhide an issue for everyone | Yes | Yes | No | No |

A shared issue cannot be deleted, because RetroShare keeps its messages. Hiding it can be undone, but friends need a version of BugShare with *Show hidden issues* to see it again. An issue that is not shared yet is really deleted.

Only the author can edit a comment. Comments cannot be deleted, and the earlier text of an edited comment stays in the network.

Comments written before a project is shared are shared with it. The earlier history of its issues is not.

## Commits from RetroGit

With the [RetroGit](https://github.com/defnax/retroGit) plugin, the *Code* page shows the commits of the project. Without it the page is hidden, or asks to install RetroGit if the project has a shared repository.

- Write the key of an issue in a commit message, such as `BUG-5`, to link the commit to the issue. The key must have the same capital letters.
- BugShare finds the RetroGit repository with the same name as the project, if it is your own or has the same owner as the project. The project owner can choose another one on the *Code* page, and everybody who receives the project sees its name and ID.
- Subscribers need RetroGit and a subscription to that repository to see its commits. They can also choose another repository, only for themselves.
- The graph in the first column shows the branches and merges. It is hidden while a search or *Only commits with issues* leaves commits out.
- Double-click a commit to open it in RetroGit, or right-click it for more actions. Click the key of an issue to open it on the *Issues* page.
- RetroGit shows the issues of a commit. Click one there to open it in BugShare.
