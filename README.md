<img src="gui/images/bugshare-logo.png" alt="BugShare logo" width="96">

# BugShare

BugShare is a bug tracker for [RetroShare](https://github.com/RetroShare/RetroShare). Collect bugs, tasks and ideas in projects, and work on them together with your friends, without a server.

![Issues list of BugShare](docs/images/bugshare-issues.png)

## What you can do

- **Issues:** Report bugs, features and tasks, and give them a status, a priority, labels and an assignee.
- **Board:** Drag issues from *To do* to *Done*.
- **Timeline:** Plan with start dates, due dates and epics.
- **Comments and history:** Discuss an issue and see who changed what.
- **Sharing:** Keep a project to yourself, or share it with everybody, a circle or a node group.
- **Code:** See the commits that belong to an issue, together with the [RetroGit](https://github.com/defnax/retroGit) plugin.

## Build and install

Build RetroShare first. Then clone BugShare into `RetroShare/plugins/` and build it:

```bash
cd ${YOUR_DIR}/RetroShare/plugins/
git clone https://github.com/RetroShare/BugShare.git
cd BugShare
qmake
make
```

The plugin is built in the `lib` folder. Copy it to the extensions folder of RetroShare and restart RetroShare:

| System | File | Copy to |
| --- | --- | --- |
| Windows | `lib/BugShare.dll` | `%APPDATA%\RetroShare\extensions6`, or `Data\extensions6` in the portable version |
| Linux | `lib/libBugShare.so` | `~/.retroshare/extensions6` |
| macOS | `lib/libBugShare.dylib` | `~/.retroshare/extensions6` |

Allow the plugin if RetroShare asks for it. You will see the BugShare logo in the main toolbar. For CMake, see [Technical information](docs/Technical.md#building).

## Getting started

1. Open BugShare in RetroShare and click *Create project*.
2. Click *New issue* to report the first bug.
3. To share the project, click *Edit project* and choose who can receive it under *Message distribution*.

Projects of your friends appear under *Other projects*. Subscribe to one to see its issues and report your own.

## More information

- [Features](docs/Features.md): everything BugShare can do, and who can change what
- [Technical information](docs/Technical.md): building, sharing through GXS and saved files
- [Project layout](docs/ProjectLayout.md): what is in which source file

## License

BugShare is free software under the GNU Affero General Public License, version 3 or later. The images have [their own licenses](docs/Technical.md#image-licenses).
