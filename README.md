# RetroShare BugShare

BugShare is a standalone bug-tracking plugin for RetroShare. It provides a project-oriented workspace for creating, reviewing, and maintaining software bugs shared with RetroShare peers.

## Current features

- Create and edit projects with a name, key, description, owner, and visibility.
- Select the project owner with RetroShare's `GxsIdChooser`.
- Create bugs from a project-specific dialog.
- Assign bugs to one of your own GXS identities or a contact, found by name or ID, or leave them unassigned.
- Search the issues by key, summary, status, labels, description, assignee, and reporter.
- Show the GXS avatars of assignees and reporters.
- Choose the issue type: Bug, Feature, Task or Epic, each with a colored icon.
- Track bug summary, description, status, priority, severity, reporter, assignee, and labels.
- See the priority as an arrow icon and the status as a colored tag in the Issues list.
- Sort the Issues list with a click on a column. Drag a column to move it. The last sorting and the order of the columns are used again after a restart, and so are the widths of the columns.
- A damaged file in the RetroShare profile is kept under another name instead of being overwritten, and the key of a deleted issue is not used again.
- Change the color of every status with *Status colors* in the *Columns* menu.
- Choose optional columns for the Issues list: Reporter, Created date, Updated date and Due date.
- Show labels as colored tags. Every label gets a color, which the user can change.
- Open a bug beside the Issues list or the Board to edit it, change its status, or delete it.
- Show the issues of a project as cards on the Board and drag them between To do, In progress, In review and Done.
- Give issues a start and a due date and add them to an epic.
- Plan on the Timeline in weeks, months or quarters. Drag a bar to change its dates, and see the progress of every epic.
- Open an issue in a window of its own with a right click in the Issues list.
- Comment on the open issue below the list, in an area with a movable border, and see in its History who changed what and when. Your own comments can be edited later, and everybody sees that they were edited.
- Read in a bar at the bottom who commented on, assigned or changed an issue since the last visit. A click on the key opens the issue.
- Navigate between project Board, Timeline, and Issues views.
- See the commits of the project on the Code page, and on every issue the commits that mention its key, if the RetroGit plugin is installed too.
- Filter issues by text and persist local test data in the RetroShare profile.
- Share projects, their issues and their label colors through GXS: with everybody, with a circle or with a node group. Other projects stay on this computer.
- Subscribe to the projects of friends, report issues in them and follow the changes.
- See the number of new and changed issues on the BugShare button and beside every project. These issues are bold until they are opened or all are marked as read.

## Sharing

A project is a GXS group. An issue is a message in that group, and every later change is a reply to it with the changed fields.

- Choose the *Message distribution* when creating or editing a project: *Public*, *Restricted to Circle* or *Restricted node group*. This shares the project with its issues. The owner can change the distribution later with *Edit project*. Everybody keeps what they have received already.
- The owner can also choose another of their own identities as the owner later. The changes made with the former identity stay valid.
- In a project for a circle, the owner, the reporters and the assignees must be members of the circle.
- Projects of friends appear under *Other projects*. Subscribe to one to receive its issues.
- Every subscriber can report issues. The project owner, the reporter and the assignee can change an issue. Only the project owner and the reporter can delete it.
- Every subscriber can comment. Comments written before a project is shared are shared with it, but the earlier history of its issues stays behind.
- Only the author can edit a comment. An edit is sent as another message, so the earlier text stays in the network. For the same reason a comment cannot be deleted.
- Issues, comments and changes are signed with the GXS identity of their author. Changes from anybody without the right to make them are ignored.

## RetroGit

BugShare and the RetroGit plugin find each other while RetroShare runs. Neither needs the other. Without RetroGit the *Code* page is hidden, or asks to install RetroGit if the project has a shared repository.

- The project belongs to the RetroGit repository with the same name, if it is your own or has the same owner as the project. The project owner can choose another one on the *Code* page. The choice is shared with the project, so everybody who receives the project sees the name and ID of the repository.
- A subscriber needs RetroGit and a subscription to that repository to see its commits. The *Code* page names the repository if it is missing. Subscribers can also choose another one, only for themselves.
- The graph in the first column shows the branches and merges. It is hidden while a search or *Only commits with issues* leaves commits out.
- A commit belongs to an issue if its message contains the key in the same letters, such as `BUG-5`.
- A double click on a commit opens it in RetroGit, and a right click shows more actions. A click on the key of an issue opens it on the *Issues* page. RetroGit shows the issues of a commit, and a click there opens the issue in BugShare.

`docs/PluginLink.md` of RetroGit describes the functions that the plugins call. They exchange only text, numbers, lists and maps, so that different versions work together.

## Project layout

```text
BugSharePlugin.*             RetroShare plugin entry point
BugShareActivity.*           Comments and changes of an issue, and their texts
BugShareFile.*               JSON files in the RetroShare profile, damaged files are kept
BugShareIssue.*              Local bug data model
BugShareSharing.*            Conversion between issues and GXS messages, and the rights
BugShareStore.*              Local issue persistence
gui/BugSharePage.*           Main BugShare page
gui/BugShareActivityView.*   Comments and history of the open issue below the issues
gui/BugShareAssigneeChooser.* Assignee list with own identities and contacts
gui/BugShareAvatars.*        Avatars of GXS identities
gui/BugShareBoard.*          Board with a column of cards per status
gui/BugShareCodeView.*       Commits of the project's RetroGit repository
gui/BugShareColors.h         Colors that suit the light and dark styles
gui/BugShareCommitGraph.*    Branches and merges beside the commits
gui/BugShareDateChooser.*    Field to pick or clear a date
gui/BugShareEpicChooser.*    Field to pick the epic of an issue
gui/BugShareExchange.*       Loads and publishes shared projects and issues
gui/BugShareIndicators.*     Priority icons and status tags
gui/BugShareIssueDialog.*    Create-bug dialog and form
gui/BugShareIssuePanel.*     Bug details, edit and delete panel
gui/BugShareIssueWindow.*    One issue with its comments and history in its own window
gui/BugShareLabelChooser.*   Field to pick, add and color labels
gui/BugShareLabels.*         Label colors and drawing of label tags
gui/BugShareLink.*           Functions that other plugins can call
gui/BugShareNavigation.*     Rows, headings and project tiles of the left navigation
gui/BugShareNoticeBar.*      Bar that says who changed what
gui/BugSharePopup.*          Placement of the chooser popups
gui/BugShareProjectDialog.*  Create/edit-project dialog and form
gui/BugShareRepositories.*   Repositories and commits of the RetroGit plugin
gui/BugShareSettings.h       Settings file of BugShare in the RetroShare profile
gui/BugShareStatusColorsDialog.* Setting for the status colors
gui/BugShareTimeline.*       Timeline with a bar per issue
gui/BugShareUserNotify.*     Number of unread issues on the BugShare button of RetroShare
interface/                   BugShare service data types
services/                    GXS service and serializers
gui/images/                  Plugin logo, button icons and license information
```

## Building

BugShare is built as part of the RetroShare plugin build. The qmake project is `BugShare.pro` and requires the RetroShare GUI and libretroshare include trees. From a configured RetroShare build environment, regenerate the Makefile with qmake and build the plugin using the normal RetroShare build command.

The CMake project is `CMakeLists.txt`. It can be added to the RetroShare CMake build with `add_subdirectory(BugShare)` in `plugins/CMakeLists.txt`, or built on its own. On Windows a build on its own needs `-DRS_BUILD_DIR=<RetroShare's CMake build directory>`.

A new source file must be added to both `BugShare.pro` and `CMakeLists.txt`, one file per line.

## License

BugShare source code is distributed under the GNU Affero General Public License, version 3 or later, consistent with RetroShare's plugin sources.

The BugShare logo in `gui/images/bugshare-logo.png`, its orange version `bugshare-notify.png` for new issues and the large original `bugshare-plugin-logo.png` are released under CC0 1.0. The original is only kept in the sources and is not built into the plugin. See `gui/images/LICENSE-CC0.txt` for the asset notice.

`gui/images/retrogit.png` is the logo of the RetroGit plugin, a recolored version of the [Git logo](https://git-scm.com/downloads/logos) by Jason Long, licensed under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/).
