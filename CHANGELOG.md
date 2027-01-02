# Changelog

Every release of Lantern is described here, newest first. A release's notes on GitHub are its section of this file.

## [Unreleased]

### Look

- Every control is drawn anew: buttons, switches, check boxes, sliders, fields, pickers, menus, tips, dialogs and the cards of copies, all from
  one set of shapes, with rounder corners and softer colors.
- They move, too. A button gives under a press, a switch's knob slides over, a tick is drawn, the shown tab's face glides to the tab you choose,
  a tip goes from one button to the next, and menus and dialogs fade away as they close. Animations on the Settings screen turns all of it off.
- Two new themes of grays alone, Neutral Dark and Neutral Light.
- The selected row of Lantern Dark is calmer, and its secondary text easier to read.
- The shown tab is filled in the Rounded tab style, and in the Classic one a tab under the pointer is lit down to the strip's line.
- The list under a setting is as wide as its button, and the keys at the foot of Go To are no longer cut off.
- In a theme of your own, Outline is the edge of every control and Outline Hover that of the one under the pointer, both while Transparency is
  off, as a see-through window takes its edges from the text's color. Outline Selection is the edge of the box you type in. A `color.hover` line in `Settings.conf` does nothing any more: `color.hoverAmount` says how strongly things light up.

### Tabs

- Settings opens in a tab like any other: it stays open while you look at another tab, can be dragged, gone to with Ctrl+Tab and found with
  Search Tabs, and closes with Ctrl+W, a middle click or its X. Ctrl+, and Esc go back to your folder and leave it open.
- A place, bookmark or drive pressed while Settings is shown, opened from its menu or by holding dragged files over it, shows at once, in the
  tab beside Settings that already has it or in a new one, rather than change the folder of the tab behind.
- Files dropped on the Settings screen no longer go into the folder behind it, and Ctrl with the wheel over it no longer zooms that folder.
- Ctrl+W with the keyboard in the inspector's folder list closes the tab rather than the window.

### Notices

- Notices show at the foot of the window over the files, in its middle or, with Notification Place on the Settings screen, at its right,
  rather than in the sidebar. They stack, the newest in front, and open under the pointer, each with all of its text and the buttons that
  copy it and keep its kind from showing again.
- A notice stays long enough to be read: six seconds, ten for a warning, and until you close it for an error or one with a button. The time
  stands still while the pointer is on the notices and while you are in another program.
- What you asked for and is done has a green check. Shift+Esc closes the newest notice.
- The progress of copies and downloads stays at the bottom of the sidebar, and Progress In Sidebar moves it to the panel's corner.

### Git

- The colors of git's marks and of warnings are the darker ones in a light theme over a see-through window too, where they were hard to read.

### Sidebar

- The button that hides a place is a minus, the + of Storage is level with the arrow beside it, and the margins at the sidebar's foot are
  even.
- Hiding places in the sidebar one right after another, or moving them or your own groups as quickly, keeps what you chose: the last change
  could be lost, with the bookmarks written in its place.
- Opening a group in the sidebar could crash Lantern while its items eased in.

### Layouts

- Loading a saved layout no longer crashes Lantern while an item is selected.

### Servers

- Closing Lantern while it connects to a server no longer ends in a crash.

## [0.4.0] - 2026-12-30

Folders on servers open over SFTP on Windows as on Linux, and their files are edited in your own programs. SVGs look as they do in a browser
far more often, and torrents download with Aria2 Next, which takes the place of aria2c.

### Servers

- Lantern opens folders on servers over SFTP on Windows too, with nothing to install: Connect to Server, or the + of Storage, asks for
  the address, the port, 22 unless you say otherwise, the user and the password. An address pasted whole, as
  `sftp://name@server:2222/folder`, fills the boxes in by itself, and the servers of `~/.ssh/config` are a click away. When a server cannot
  be reached, the window says why and keeps what you typed. An address typed into Go To connects as well.
- A server connected to stays in Storage beside the drives, with a dot that says whether it is connected, and is one click away the next time.
  Its menu renames it, copies its address, disconnects it or takes it off the list.
- Files are copied to and from a server, between servers, and dragged and pasted, as between folders, with the usual progress.
- A server seen for the first time shows its key's fingerprint before anything is sent to it, and one whose key has changed is not connected
  to without a clear yes. A password goes only to a server you trust, when it accepts none of your keys, and is kept only if you say so, in
  Windows' own store.
- The inspector shows a server's files as any other. One over 10 MB is brought down only once you ask for it with Download and Show.
- A server's file opens in your usual program, and each save goes back to the server at once. A pencil marks it in the list, in amber while
  what was saved is still on its way. If someone else changed the file meanwhile, Lantern asks whether to replace theirs, to save yours
  beside it, or neither. What is saved without a connection goes once it is back, and Lantern does not quit before it is there without asking.
- A connection that is lost comes back by itself, and the folder stays in sight until then.
- A server has no bin, so what is deleted there is gone for good, and Lantern asks first. Files dragged off a server land only in folders
  Lantern shows: to give one to another program, copy it to a folder on the computer first.
- On Linux, connecting to a server for the first time works, with the same questions, where it used to fail.

### Inspector and thumbnails

- SVGs look as they do in a browser far more often, and are drawn more than twice as fast: shapes cut by a clip path, styles by class,
  pictures within a drawing, sharp borders in gradients and thin curves are all drawn now. Text, masks and filters still are not.
- An SVG made to take forever, as one with a dashed line far longer than the drawing, no longer keeps Lantern busy for good once its folder
  is shown.
- Compressed .blend files show sooner, and a damaged one no longer has Lantern read past its data.
- On Linux, JPEGs show several times sooner where `libturbojpeg` is installed, and a large photo comes roughly at first there too.
- On Linux, PPM and PGM pictures written as plain text show too.

### Torrents

- Torrents download with [Aria2 Next](https://github.com/AnInsomniacy/aria2-next) (`aria2-next` on the `PATH`), which is maintained and
  based on libtorrent, in place of `aria2c`, which Lantern no longer uses. How far a download is is kept in Lantern's cache folder, so no
  `.aria2` file lies beside what it downloads any more. What `aria2c` had downloaded of a torrent is checked and kept.
- Stopping a download from its card no longer removes files that were there before it began.

## [0.3.0] - 2026-12-24

Go To opens in a window of its own, from any program too, a video's bar shows small pictures of where it leads, large photos show several
times sooner, and Lantern takes less memory.

### Go To

- On Windows Go To (Ctrl+P) opens in a window of its own, in the middle of the screen, rather than over Lantern's. Turn it off under
  Settings, General, "Go To In Its Own Window".
- Win+Alt+P opens it over any program while Lantern runs, minimized too. A folder chosen there brings Lantern forward with it in a new tab, a
  file opens in its app, and Escape goes back to the program you were in. The key is "Go To From Any Program" under Settings, Shortcuts.
- `lantern --go-to` opens Go To from a script or a key of the desktop's, on Linux too.
- Typing the path of a folder with tens of thousands of files, and a name after it, no longer lags.

### Inspector

- A large photo shows several times sooner: a rough copy of it comes first, sharp enough to fill the inspector, and all of it takes its place
  once it is read, with the zoom kept. On Windows every large JPEG has one; other pictures, and all of them on Linux, where the system keeps
  a thumbnail of them. Going through a folder of photos no longer reads each of them whole.
- Progressive JPEGs, as many sites save them, are read in about two thirds of the time on Windows.
- A file that changes while the inspector shows it, as a log does, shows its new contents, with the scroll and the selection kept.
- Pointing at a video's bar, or dragging it, shows a small picture of that place over it, and the video plays on meanwhile. It used to show in
  the video's place a frame from up to ten seconds before, and then jump to another once the bar was let go.
- A video's bar shows as soon as the video does, rather than once the pointer moves.
- Videos play with animations turned off, and take less of the processor: only their own frames are drawn.
- A file whose text is one very long line, as minified scripts are, shows, scrolls and is selected smoothly. A 2 MB one took half a second
  for every frame.
- A damaged USD model no longer crashes Lantern.

### Lists

- Scroll bars stay out of sight until a list scrolls, and fade a second after it stops. The pointer at a list's right edge brings its bar back, to drag.
- A big folder with a file written to all the time no longer keeps the processor busy: it is listed again after a pause that grows with its size.
- The largest thumbnails in a big window are loaded once, rather than over and over while they show.
- Selecting everything in a huge folder with the inspector open no longer slows the window down.

### Startup

- "Window Opening" under Settings, Appearance says how the window opens on Windows. Standard, the default, is as before: Windows eases it in, and
  a see-through one is clear for a moment before its blur comes. Smooth keeps it solid until then, coming back from the taskbar too, and
  Instant shows it whole at once, without an animation.
- A see-through window opens so from its first moment without a `transparent` line in the settings file too, rather than turning so.

### Files and menus

- Undoing a delete finds the item on any drive, not only the system one.
- Copies, folder sizes and other long work no longer hold up opening folders, icons and previews.
- Looking through many files on Windows no longer leaves a thread behind for each one's menu.

### Memory

- A folder of 100,000 files takes about 80 MB less while it shows.
- Pictures, models and PDF pages in a closed inspector or a tab in the background, and thumbnails once the icon view is left, give their
  memory back after 15 seconds, up to 130 MB of it. They are read again as they show, zoomed and moved as they were.
- The index of the drives, which Go To searches with Alt+E, leaves memory a minute after the last search, about 200 MB for four million
  files, and is read back from the disk in a tenth of a second.
- Copying thousands of files into the folder they are in no longer holds on to memory afterwards.

## [0.2.0] - 2026-12-22

Lantern opens about three times as fast, has a Settings screen in place of the Options popup, and plays videos in the inspector.

### Startup

- The window shows its folder, sidebar and icons in about a third of the time it took on Windows. Its first frames are drawn without
  waiting for the graphics driver, which opens behind them; letters and icons are drawn as they are first needed; and measuring
  folders, Git and other work in the background starts once the window shows.
- The phones and cameras of the last run have their rows in the sidebar from the first frame.

### Settings

- Options are now a Settings screen of their own, in place of the panels, as Sonora's settings are a page. A Settings tab shows in
  the tab strip; clicking another tab, the tab's cross or Escape goes back to the panels.
- The screen has a search box and six tabs: General, Appearance, Files, Mouse and Keys, Inspector and Media, and Shortcuts. Each tab's
  settings are in named groups, with what a setting does in the tip of its (i).
- The search finds any setting or command by its name or description, in English too and typed with the other keyboard layout. A
  result opens its tab, scrolls to the setting and lights it for a moment.
- Shortcuts lists every command with its hotkeys, which a click changes, as in the command palette.
- Controls are Sonora's: switches, pickers, segmented choices for a few short ones, sliders with their value beside them, and a button
  that sets a setting back to its default.
- Color schemes are now themes, chosen from cards that show Lantern in each theme's colors. The System card follows the system's light
  and dark mode, with a Light Theme and a Dark Theme of your choice (`theme.dark` is new). A built-in theme is copied to change its
  colors.
- The Settings button is at the foot of the sidebar, beside a button for the command palette, with a dot while a newer version waits.
  The gear and its main menu at the top right are gone, and so is F10; the version, updates and Lantern Setup are under About in
  General.

### Inspector

- Videos play in the inspector with their sound, through FFmpeg on the PATH. A frosted bar under the picture, or over its bottom while
  the pointer moves there, has Play or Pause, the time, a bar to seek by, the length and the speaker, over which a slider rises that a
  drag or the wheel sets how loud by.
- Seeking shows the nearest keyframe at once, and while the bar is dragged, then plays on from the very frame. Alt+Shift+Left and
  Alt+Shift+Right seek five seconds either way.
- A video waits for its Play and starts with its sound off. Settings, under Inspector and Media, have Play Videos at Once and Start
  Videos Muted to change either (`video.autoplay`, `video.muted`).
- A video the system has no picture of shows one sooner.
- Pausing an audio file stops its sound at once, rather than playing on for a moment.
- The names of the codecs Compress Video encodes to no longer overlap.

### Command palette and Go To

- They keep their height when scrolled to the end of their list, whose last row then lines up with their bottom.
- They open and close smoothly, rising into place at their own size, and open over a see-through window looking as they will once in.
- The thumb of their scroll bar can be dragged.

### Sidebar

- Its rows are lit a control tall, 32 pixels, 3 apart, as Sonora's are, rather than across the room between them.
- Its toggle keeps still while the sidebar slides in and out.

## [0.1.0] - 2026-12-18

The first release of Lantern, a fast, good-looking file manager for Windows and Linux.

### A new look

- The title bar and the sidebar are one piece, and the panels lie on them as a sheet with a rounded corner where it meets the
  sidebar, which follows the sidebar as it slides.
- The interface is set in Inter at 14 pixels, carried in Lantern, with the characters it lacks taken from the system's font. Sizes
  are even and roomy: a 36 pixel title bar, 32 pixel rows, 26 pixel buttons rounded by 6, and a 195 pixel sidebar. Font Size in
  Options now counts pixels, 14 being the usual size.
- The sidebar's sections are titled in small dim letters, its names are dim but the folder shown, and it springs in and out with a
  slight overshoot. Its toggle sits at the window's top left, where it stays with the sidebar hidden.
- Tabs join the panel with curved sides by default and are filled as the panels are; flat, rounded tabs apart from one another are
  an option (`tabs.style = rounded`). A tab's close button lights a small circle round its cross, and the plus sits right after the
  tabs.
- The main menu is a gear beside the window's buttons.
- The inspector springs open with a slight overshoot.
- Menus, the palette and the other floating boxes blur and tint what is under them.
- A new built-in color scheme, Sonora Dark, with gray rather than blue highlights.
- A new app icon: the folder in a clearer, more saturated blue that stands out on dark taskbars.

### The window

- The window is see-through by default, over a plain blur of what is behind it, which stays blurred while another window has the
  focus. Its tint covers 80% of the blur and the floating boxes' 60% (`glass.opacity`, `glass.popupOpacity`); `transparent =
  false` turns it off.
- A first start opens a 1440 by 900 window in the middle of the screen, smaller with the same shape on a small screen; the size and
  place you leave it at come back on the next start.

### Defaults

- Hidden files are shown (`files.hidden = false` hides them).
- Compress Video encodes at a constant quality of 19.

### From Filey

- Filey's settings folder, `%APPDATA%\Filey` or `~/.config/filey`, moves to Lantern's on the first start when Lantern has none yet.
- The environment variables are named `LANTERN_*`.
- Update checks, the Setup page's link and crash reports go to this repository.

[0.4.0]: https://github.com/sodaqs/lantern/releases/tag/v0.4.0
[0.3.0]: https://github.com/sodaqs/lantern/releases/tag/v0.3.0
[0.2.0]: https://github.com/sodaqs/lantern/releases/tag/v0.2.0
[0.1.0]: https://github.com/sodaqs/lantern/releases/tag/v0.1.0
