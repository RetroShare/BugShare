# Project layout

[Back to the README](../README.md) | [Technical information](Technical.md)

`.*` stands for the `.cpp`, `.h` and `.ui` files with that name.

## Main folder

| File | Purpose |
| --- | --- |
| `BugShare.pro`, `CMakeLists.txt` | Project files for qmake and CMake |
| `bugshare_version.h.in` | Version number of BugShare; `bugshare_version.h` is generated from it |
| `BugShare_images.qrc` | Images that are built into the plugin |
| `BugSharePlugin.*` | RetroShare plugin entry point |
| `BugShareActivity.*` | Comments and changes of an issue, and their texts |
| `BugShareFile.*` | JSON files in the RetroShare profile, damaged files are kept |
| `BugShareIssue.*` | Data of an issue |
| `BugShareSharing.*` | Conversion between issues and GXS messages, and the rights |
| `BugShareStore.*` | Issues of all projects, saves those that are not published |

## interface and services

| File | Purpose |
| --- | --- |
| `interface/rsBugShare.h` | Data types and functions of the BugShare service |
| `services/p3BugShare.*` | GXS service |
| `services/rsBugShareItems.*` | Items that are sent through GXS, and their serializer |

## gui

| File | Purpose |
| --- | --- |
| `gui/BugSharePage.*` | Main BugShare page |
| `gui/BugShareActivityView.*` | Comments and history of the open issue below the issues |
| `gui/BugShareAssigneeChooser.*` | Assignee list with own identities and contacts |
| `gui/BugShareAvatars.*` | Avatars of GXS identities |
| `gui/BugShareBoard.*` | Board with a column of cards per status |
| `gui/BugShareCodeView.*` | Commits of the project's RetroGit repository |
| `gui/BugShareColors.h` | Colors that suit the light and dark styles |
| `gui/BugShareCommitGraph.*` | Branches and merges beside the commits |
| `gui/BugShareDateChooser.*` | Field to pick or clear a date |
| `gui/BugShareEpicChooser.*` | Field to pick the epic of an issue |
| `gui/BugShareExchange.*` | Loads and publishes shared projects and issues |
| `gui/BugShareIndicators.*` | Priority icons and status tags |
| `gui/BugShareIssueDialog.*` | Dialog to create an issue |
| `gui/BugShareIssuePanel.*` | Panel to see, edit and delete an issue |
| `gui/BugShareIssueWindow.*` | One issue with its comments and history in its own window |
| `gui/BugShareLabelChooser.*` | Field to pick, add and color labels |
| `gui/BugShareLabels.*` | Label colors and drawing of label tags |
| `gui/BugShareLink.*` | Functions that other plugins can call |
| `gui/BugShareNavigation.*` | Rows, headings and project tiles of the left navigation |
| `gui/BugShareNoticeBar.*` | Bar that says who changed what |
| `gui/BugSharePopup.*` | Placement of the chooser popups |
| `gui/BugShareProjectDialog.*` | Dialog to create or edit a project |
| `gui/BugShareRepositories.*` | Repositories and commits of the RetroGit plugin |
| `gui/BugShareSettings.h` | Settings file of BugShare in the RetroShare profile |
| `gui/BugShareSettingsDialog.*` | Settings window |
| `gui/BugShareStatusColorsDialog.*` | Setting for the status colors |
| `gui/BugShareTimeline.*` | Timeline with a bar per issue |
| `gui/BugShareUserNotify.*` | Number of unread issues on the BugShare button of RetroShare |
| `gui/images/` | Logos, icons and license information |
