# agent-town for macOS: changelog

What changed in each release of the macOS app. Each version is tagged `v<version>` in this repository, and `git log v<previous>..v<version> -- app/macos` lists its commits. The Windows app and the town-link plugin have their own changelogs and version numbers. Whether an app and a town-link work together depends only on the protocol version.

## 1.0.32 (2026-12-15)

- Fixed: after the app had run for some hours, a character could stretch into a long striped streak across the office, and colored patches could flash over a corner of the window for a moment. Each walk carried on a tiny error in the character's size, which grew walk after walk; characters now keep their size however long the app runs.

## 1.0.31 (2026-12-13)

- Uses less CPU. The office is no longer drawn while no one can see it: with its window covered, minimized, on another Space or hidden, with the screen locked or the display off, the app uses about a tenth of a CPU core instead of about half of one. The labels over the office are redrawn only when something in them changes.

## 1.0.30 (2026-12-07)

- Fixed: now and then a large colored shape flashed across the office for about a second, filling the window. Something a character idling on the bench held could grow out of shape; it now keeps its size.

## 1.0.29 (2026-12-02)

- The context bar fills toward the point where Claude Code compacts the conversation on its own, and says so: "184k / 367k auto-compact (50%)". It turns amber and red as compaction nears, instead of stopping near 37% of a 1M window and dropping. Needs town-link 1.0.8; with an older town-link, or with auto-compaction off, the bar fills toward the end of the window as before.

## 1.0.28 (2026-11-27)

- Fixed: the office could go empty (only the name tags and bars, with no floor, characters or sounds) when you dragged its window slowly from one display to another. The redraw that 1.0.27 added for a disconnected display caused it, and it is removed again.

## 1.0.27 (2026-11-27)

- Fixed: after a display was disconnected (a virtual or external display, with the office window on it), the office could stay empty and silent: only the labels were drawn, over a blank floor, and no sounds played, until the app was restarted. The office now redraws itself when the display setup changes or the window moves to another screen.

## 1.0.26 (2026-11-26)

- Fixed: the town-link update notice no longer disappears when you close your Claude Code sessions to update. It now also checks the town-link Claude Code has installed, so the notice and the update commands stay until you have run them, even with no session open. Once town-link is updated, sessions started before the update are listed with "Restart them" instead.

## 1.0.25 (2026-11-26)

- Fixed: after the Mac slept, the office could lose work still under way, such as an operator running a long background command. Time asleep no longer counts as a session falling silent.

## 1.0.24 (2026-11-26)

- Fixed: an event with an empty session or project ID (which an older town-link could send while a session was starting, for example right after a restart) no longer adds a nameless block that stays after the session ends. Update town-link to 1.0.6 too.

## 1.0.23 (2026-11-26)

- The office window keeps its place on a second display across restarts. Before, if that display was not ready yet when agent-town opened at login, the window opened somewhere else and its saved place was lost; now the window moves back when the display connects, unless you have moved it yourself in the meantime.

## 1.0.22 (2026-11-26)

- Settings → Large view is gone: the office now grows with the window, so make the window larger to see it larger. If you used Large view, you may need to resize the window once.
- A window you made wider keeps its larger office when a project block comes or goes; before, its height was reset to the normal size.

## 1.0.21 (2026-11-26)

- A large window is filled: maximized or in full screen, the office grows to fit the window (up to three times its normal size), and its names, signs and context bars grow with it. Before, it stayed at its normal size in the middle.
- In a wide window, project blocks sit side by side in two or more columns, with the executive office centered above them. A narrow window keeps one column.
- A click on the menu bar icon brings back a closed office window. While the window is showing, a click opens the menu as before; a right-click or Control-click always opens it.

## 1.0.20 (2026-11-17)

- A statement card is drawn above the block signs ("Executive office", project names) and every other tag, so a sign no longer covers it.

## 1.0.19 (2026-11-17)

- A character's statement (what the CEO hears when walking up to them) is drawn above the context bars, not under them.
- Fixed the CEO getting stuck against the server racks on a long click-to-walk: the route could graze the padded edge of a rack row and the CEO stopped pressed against it.

## 1.0.18 (2026-11-16)

- The tip at the bottom of the window wraps inside a narrow window instead of running past its edges.

## 1.0.17 (2026-11-16)

- A new installation now opens in the top-right corner of the screen at the smallest width, instead of a big window. Its height fits the office and follows it as project blocks come and go, until you resize the window yourself; then it keeps your size and place.

## 1.0.16 (2026-11-15)

- The office now starts in compact view (half size, for a laptop screen). Settings → Office has **Large view** (off by default) for the full-size office; it takes effect after a restart. This replaces the Compact view setting, so everyone starts in compact view until they turn on Large view.
- The first sound after a long idle is no longer lost on a USB speaker: a moment of silence wakes the output first, so that sound comes after a short pause.

## 1.0.15 (2026-11-14)

- Break time: when a project has been idle for a while, the people on its bench find ways to pass the time. See for yourself. They stop as soon as work comes in, or when the CEO comes over to talk.
- The update check at launch tries again after 1, 2, 5 and 10 minutes when it fails, as it can at login before the network is up.
- Fixed: the two seated characters on the bench sat on the sofa's arms, and the corner of the L-shaped sofa covered the one on the right. The bench now has a straight sofa, with both seated on top of its cushions instead of sunk into the seat, and characters walk around the sofa to sit down instead of through it.

## 1.0.14 (2026-11-14)

- Settings → Office → Hide the window when no Claude Code session is open (off by default). With it on, the office window hides a few seconds after the last session closes, and comes back when a session opens. Show agent-town in the menu shows it anyway.
- Settings: Hide after is indented under Hide idle project blocks, which it belongs to.

## 1.0.13 (2026-11-13)

- Fixed: with Stay on top on, Settings, Updates and About opened behind the office window. They now open above it.

## 1.0.12 (2026-11-13)

- Check now in Settings → Updates opens the Updates window when it finds a newer app or town-link.

## 1.0.11 (2026-11-13)

- The bundle ID is now `ai.careactive.agenttown-claude-code`. Settings start afresh; remove an older install first.
- The Updates window's town-link commands use the marketplace's new name, `town-link@agent-town-claude-code`.

## 1.0.10 (2026-11-13)

- The repository is now `samsonchen/agent-town-claude-code`, and so is the Homebrew tap. The update check, the About link and the Updates window's commands use it.
- The endpoint file is now in `~/Library/Application Support/agent-town-claude-code`. Use town-link 1.0.4 or later, which looks for it there.
- Release notes give the `.dmg`'s SHA-256.

## 1.0.9 (2026-11-13)

- Releases are titled "agent-town for macOS <version>", beside the Windows app's releases. The update check is unchanged: it goes by the `v<version>` tag.

## 1.0.8 (2026-11-12)

- Update notices: the app checks GitHub once a day for a newer app and a newer town-link. When one is out, a red dot appears on the menu bar icon, the menu says which, and the Updates window shows how to update with Homebrew or the `.dmg`. No system notifications.
- Compact view (Settings): the office at half size, its text at three quarters. It takes effect after a restart.
- The window can be made as small as 320 × 240. When the office doesn't fit, the view scrolls by itself to where people are walking, and pauses for a while after you scroll it yourself.

## 1.0.7 (2026-11-12)

- Hidden blocks' context bars always sit under the executive office.

## 1.0.6 (2026-11-12)

- Hidden project blocks keep their context bars on screen.

## 1.0.5 (2026-11-12)

- Hide idle project blocks (Settings → Office), after a time you choose.
- Show tips moved from the menu to Settings.

## 1.0.4 (2026-11-12)

- Settings → Sounds: Ticket dispatched, Work done and Approval needed, each on or off, and a sound only when a task takes at least a number of seconds you choose. The labels match the Windows app's.

## 1.0.3 (2026-11-11)

- Fixed: started by Open at login, the app did not open the office window. It now does.
- The app has its own version number, apart from town-link's.

## 1.0.2 (2026-11-11)

- The app is checked against the expected building state of each recorded fixture, the same states the Windows app is tested against. Nothing a user would notice.

## 1.0.1 (2026-11-11)

Includes 1.0.0 and 0.3.1, which were not released on their own.

- Fixed: a Chief of Staff whose session ended while walking in with a desk vanished and left the desk behind. The Chief now carries it out.
- A town-link with a newer protocol version is told so (HTTP 426), and `/town` says to update.

## 0.3.0 (2026-11-11)

- Stay on top: a menu bar toggle that keeps the office window above other apps.
- Settings → Opacity, from 10% to 100%.
- Click the floor to walk the CEO there, or the CEO's desk to send the CEO back.
- `release.sh --publish` publishes the release and pushes the Homebrew cask.

## 0.2.9 (2026-11-11)

- Fixed: resumed agents left staff stuck at their desks.
- Messages between agents show as readable notes.

## 0.2.8 (2026-11-11)

- Fixed: operators stayed in the server room after a subagent's background task ended.
- The server room has a label.

## 0.2.7 (2026-11-11)

- The first signed and notarized build: it opens with no "Open Anyway" step.

## 0.2.6 (2026-11-11)

- The menu bar icon is the system building symbol again.

## 0.2.5 (2026-11-11)

- An app icon and a menu bar icon.

## 0.2.4 (2026-11-11)

- A turn that starts without a prompt, such as after a `!` command, shows in the office.

## 0.2.3 (2026-11-11)

The first published build, not signed (macOS asked for Open Anyway once). Installs with Homebrew.

- The office: the executive office as a strip at the top, with the CEO, the Inspector at reception and the Dispatcher's schedule board; under it one block per open project, stacked in one column, with the window growing to fit.
- Each block: its Chief of Staff taking tickets and phoning reports back, staff at desks by role, operators in the server room, the resource bench with its speaker, and the `/compact` scene.
- The context bar, task titles and model badges.
- Walking the CEO with the arrow keys.
- The menu bar menu: show the window, sound, tips, language, Open at login, and About.
- The window opens where it was when the app last quit.
- English and Traditional Chinese.
