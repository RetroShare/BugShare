# Technical information

[Back to the README](../README.md) | [Project layout](ProjectLayout.md)

## Building

BugShare is built together with the RetroShare plugins. Its folder must be `plugins/BugShare` in the RetroShare sources, because it needs the headers of the RetroShare GUI and libretroshare.

### qmake

The project file is `BugShare.pro`. The commands are in the [README](../README.md#build-and-install). Run `qmake` again after `BugShare.pro` has changed. On Windows, RetroShare must be built first, because the plugin is linked against it.

### CMake

The project file is `CMakeLists.txt`. There are two ways to use it:

- Add `add_subdirectory(BugShare)` to `plugins/CMakeLists.txt` to build it with RetroShare.
- Build it on its own with the commands below. On Windows the first one also needs `-DRS_BUILD_DIR=<RetroShare's CMake build directory>`.

```bash
cd ${YOUR_DIR}/RetroShare/plugins/BugShare
cmake -B build
cmake --build build
```

The plugin is then in `build/plugins`, with the name `libBugShare`.

`RS_USE_CALENDAR` must have the same value as in the RetroShare build, or the plugin crashes at startup. It is on by default.

### Adding a source file

Add a new source file to both `BugShare.pro` and `CMakeLists.txt`, one file per line.

### Version number

The version number is in `bugshare_version.h.in`. Change it there for a new version. qmake or CMake adds the git commit and writes `bugshare_version.h`, which must not be edited. RetroShare shows the version in its plugin settings, and the About box of BugShare shows it with the commit.

## Sharing through GXS

A shared project is a GXS group. An issue is a message in that group, and every later change is a reply to it with the changed fields. A comment is a reply too.

- Issues, comments and changes are signed with the GXS identity of their author. Changes from anybody without the right to make them are ignored. See [who can do what](Features.md#who-can-do-what).
- An edited comment is sent as another message, because a message cannot be changed or removed from the network.
- Hiding an issue sends a mark, and unhiding it sends another one. The later mark counts. Versions of BugShare without *Show hidden issues* do not know the second mark, so the issue stays hidden there.
- If the owner chooses another of their own identities, the changes made with the former identity stay valid.
- If two people use the same key at the same time, the later issue gets an addition, such as `BUG-5-a1b2c3`. If only one of them is hidden, the hidden one gets it.
- The label colors and the RetroGit repository are part of the project.

## Saved files

BugShare saves these files in the RetroShare profile:

| File | Content |
| --- | --- |
| `bugshare_projects.json` | Your own projects |
| `bugshare_issues.json` | Issues that are not published, with their comments and history |
| `bugshare_deleted.json` | Highest numbers of deleted issues, so that no key is used again |
| `bugshare_labels.json` | Label colors |
| `bugshare_settings.ini` | Columns, status colors and other settings of the window |

Shared projects, including those of friends, and their issues are kept in the GXS database `bugshare_db`.

A damaged JSON file is not overwritten. BugShare keeps it with `.damaged-` and the time added to its name.

## Connection to RetroGit

BugShare and RetroGit find each other while RetroShare runs. Neither needs the other to build or to start. They exchange only text, numbers, lists and maps, so that different versions work together.

`docs/PluginLink.md` of [RetroGit](https://github.com/defnax/retroGit) describes the functions that the plugins call. The part of BugShare is in `gui/BugShareLink.*` and `gui/BugShareRepositories.*`.

## Image licenses

- The BugShare logo `gui/images/bugshare-logo.png`, its orange version `bugshare-notify.png` for new issues and the large original `bugshare-plugin-logo.png` are released under CC0 1.0. The original is only kept in the sources and is not built into the plugin. See [LICENSE-CC0.txt](../gui/images/LICENSE-CC0.txt).
- `gui/images/retrogit.png` is the logo of the RetroGit plugin, a recolored version of the [Git logo](https://git-scm.com/downloads/logos) by Jason Long, licensed under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/).
