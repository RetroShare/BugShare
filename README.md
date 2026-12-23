# RetroShare BugShare

BugShare is a standalone bug-tracking plugin for RetroShare. It provides a project-oriented workspace for creating, reviewing, and maintaining software bugs shared with RetroShare peers.

## Current features

- Create and edit projects with a name, key, description, owner, and visibility.
- Select the project owner with RetroShare's `GxsIdChooser`.
- Create bugs from a project-specific dialog.
- Assign bugs to one of your own GXS identities or a contact, found by name or ID, or leave them unassigned.
- Show the GXS avatars of assignees and reporters.
- Choose the issue type: Bug, Feature, Task or Epic, each with a colored icon.
- Track bug summary, description, status, priority, severity, reporter, assignee, and labels.
- Show labels as colored tags. Every label gets a color, which the user can change.
- Open a bug beside the Issues list or the Board to edit it, change its status, or delete it.
- Show the issues of a project as cards on the Board and drag them between To do, In progress, In review and Done.
- Give issues a start and a due date and add them to an epic.
- Plan on the Timeline in weeks, months or quarters. Drag a bar to change its dates, and see the progress of every epic.
- Navigate between project Board, Timeline, and Issues views.
- Filter issues by text and persist local test data in the RetroShare profile.
- Exchange project and bug data through the plugin's GXS service layer.

## Project layout

```text
BugSharePlugin.*             RetroShare plugin entry point
BugShareIssue.*              Local bug data model
BugShareStore.*              Local issue persistence
gui/BugSharePage.*           Main BugShare page
gui/BugShareAssigneeChooser.* Assignee list with own identities and contacts
gui/BugShareAvatars.*        Avatars of GXS identities
gui/BugShareBoard.*          Board with a column of cards per status
gui/BugShareColors.h         Colors that suit the light and dark styles
gui/BugShareDateChooser.*    Field to pick or clear a date
gui/BugShareEpicChooser.*    Field to pick the epic of an issue
gui/BugShareIssueDialog.*    Create-bug dialog and form
gui/BugShareIssuePanel.*     Bug details, edit and delete panel
gui/BugShareLabelChooser.*   Field to pick, add and color labels
gui/BugShareLabels.*         Label colors and drawing of label tags
gui/BugSharePopup.*          Placement of the chooser popups
gui/BugShareProjectDialog.*  Create/edit-project dialog and form
gui/BugShareTimeline.*       Timeline with a bar per issue
interface/                   BugShare service data types
services/                    GXS service and serializers
gui/images/                  Plugin logo, button icons and license information
```

## Building

BugShare is built as part of the RetroShare plugin build. The qmake project is `BugShare.pro` and requires the RetroShare GUI and libretroshare include trees. From a configured RetroShare build environment, regenerate the Makefile with qmake and build the plugin using the normal RetroShare build command.

## License

BugShare source code is distributed under the GNU Affero General Public License, version 3 or later, consistent with RetroShare's plugin sources.

The BugShare logo in `gui/images/bugshare-plugin-logo.png` is released under CC0 1.0. See `gui/images/LICENSE-CC0.txt` for the asset notice.
