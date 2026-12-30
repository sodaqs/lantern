<h1 align="center"><img src="Source/Resources/Lantern.svg" width="48" alt=""><br>Lantern</h1>

<p align="center">A fast, good-looking file manager for Windows and Linux that you can shape to your taste.</p>

<p align="center"><img src=".github/screenshot.png" alt="Lantern: tabs, the sidebar, a folder of pictures and the inspector showing one of them, in its see-through glass window over colorful waves"></p>

Lantern is a native file manager written in C, drawn on the GPU and quick to start. It has tabs and splits, a rich inspector, and a
clean, flat look: tabs joined to the panel, a see-through glass window, frosted menus and soft spring animations. Almost every part of the window can be shown, hidden or
restyled, so it can be as busy or as minimal as you like.

## Features

**Browsing**
- Tabs and split panels, with layouts you can save and restore
- Details, list, icon and Miller column views, with thumbnails and folder sizes
- Filter as you type, or flatten a folder with all its subfolders into one list
- Grouping by name, type, date or size, and a folder tree in the sidebar
- Archives (zip, 7z, rar, tar, cab) open as folders, even archives inside archives
- Drag files over a folder and hold to open it and drop deeper

**Inspector** (press Space)
- Text with syntax highlighting, images, SVG, PDF, Word, Excel, archives and hex
- 3D models: OBJ, STL, PLY, glTF, FBX, .blend, USD, Collada, 3DS and 3MF
- Audio waveforms and tags, and videos played with their sound, with previews along the bar
- Disk usage of a folder or drive as a treemap
- File details: path, size, dates, hard links, picture size

**Look and feel**
- Tabs joined to the panel with curved sides, as Chrome's, or rounded, flat ones
- Menus and popups frosted over what is under them, with the blur and tint you choose
- A see-through glass theme over a blur of what is behind the window, or Windows' Mica
- Built-in themes (Lantern Dark, Catppuccin, Nord, Gruvbox, Tokyo Night, One Dark, Sonora Dark), picked from previews, a light and a
  dark one following the system, your own themes, and colors taken from your wallpaper
- Sized as Sonora is: Inter at 14 pixels, a 36 pixel title bar and 32 pixel rows, the sidebar's toggle at the top left and
  Settings at the foot of the sidebar
- Lucide icons throughout, spring animations, and a status bar, sidebar filter and tab list button you can turn on or off

**Everyday tools**
- A command palette that runs any command by name (Ctrl+Shift+P), and Go To for recent, bookmarked or typed paths (Ctrl+P). On Windows Go To opens in the middle of
  the screen in a window of its own, and Win+Alt+P opens it over any program while Lantern runs; both are settings. On Linux, bind
  a key of the desktop's to `lantern --go-to`
- Every hotkey can be changed
- Git status in the list, branch switching and a safe pull
- Servers over SFTP, kept in Storage beside the drives: give the address, the user and the password, paste an `sftp://` address, or pick a
  server from `~/.ssh/config`, and its folders open as any other. Their files show in the inspector and open in your programs, and what you
  save goes back to the server. On Windows nothing needs to be installed: the connection is made by Windows' own OpenSSH
- OneDrive, Google Drive, iCloud Drive and MEGA in Places, network shares, phones and cameras, and on Linux `smb://`, `ftp://` and WebDAV
- Linux desktop integration: Show in Folder, Templates, Open With, Nemo actions, Open as Root
- English, Chinese, French, German, Polish, Portuguese, Russian and Spanish, or your own translation
- An [MCP server](#ai-agents-mcp) for AI agents (`lantern --mcp`)

## Make it yours

Everything below is on the **Settings** screen, which the Settings button at the foot of the sidebar and Ctrl+, open, in place of
the panels. Its tabs are General, Appearance, Files, Mouse and Keys, Inspector and Media, and Shortcuts, where every command's hotkeys
can be changed; its search finds any setting or command, goes to its tab and lights it for a moment. About, under General, has the
version, updates and Lantern Setup.

The settings are kept in `Settings.conf`, which **Edit Settings File** opens with every setting described. It lives in
`%APPDATA%\Lantern` on Windows and `~/.config/lantern` on Linux.

| Setting | What it does |
| --- | --- |
| `theme` | The theme, built in or your own; without it, `theme.light` and `theme.dark` follow the system's light and dark mode |
| `font`, `scale` | The interface's font (Inter, which Lantern carries, unless you pick another) and its size: Font Size 14 is the usual size |
| `transparent` | The see-through glass theme, on by default |
| `tabs.style` | `classic` tabs joined to the panel (the default) or `rounded` ones |
| `statusbar` | The bar at the bottom of each panel, off by default; it shows while you filter either way |
| `sidebar.filter` | The filter box at the top of the sidebar, off by default (Alt+F filters anyway) |
| `tabs.list` | The title bar's button for searching tabs, off by default (Ctrl+Shift+A searches anyway) |
| `glass.blur`, `glass.popupOpacity` | How much menus and popups blur what is under them, and how much their color covers it |
| `animations` | Turn animations off |
| `hotkey.<Command>` | Your own hotkeys for any command |

## Optional tools

Lantern uses these when they are on your `PATH`. Without them, their features stay hidden.

| Tool | What it adds |
| --- | --- |
| [FFmpeg](https://ffmpeg.org/) (`ffmpeg`, `ffprobe`) | Audio and video playback, waveforms, tags and covers, **Convert Audio** (MP3, AAC, Opus, FLAC), video frames and details, and **Compress Video** on the graphics card |
| [yt-dlp](https://github.com/yt-dlp/yt-dlp) | Paste a video's web address into a folder to download it |
| [Aria2 Next](https://github.com/AnInsomniacy/aria2-next) (`aria2-next`) | Torrents: paste a magnet link, pick the files and download. Rename the file from its releases to `aria2-next` (`aria2-next.exe` on Windows) |
| [Git](https://git-scm.com/) | The Git column, branches and pull |

## Install

Get the latest release from the [Releases](https://github.com/sodaqs/lantern/releases/latest) page, or [build Lantern from source](#build).

### Windows

Download `Lantern-<version>-windows-x64.zip`, unzip it and run `Lantern.exe`. **Lantern Setup** in Settings, under About, installs it for your
user, with shortcuts, the `PATH` entry and the option to make it your default file manager, Win+E included.

### Linux

This installs the latest release for your user (`~/.local/bin`, with a desktop entry and icons) and makes it the file manager other
programs use for Show in Folder. It needs Wayland, `freetype2` and `fontconfig`. `libarchive` opens archives, and with
`libturbojpeg` JPEGs show faster.

```sh
curl -sSL https://raw.githubusercontent.com/sodaqs/lantern/main/install.sh | bash -s install
```

To uninstall it (your settings in `~/.config/lantern` stay):

```sh
curl -sSL https://raw.githubusercontent.com/sodaqs/lantern/main/install.sh | bash -s uninstall
```

### Updates

Lantern checks GitHub once a day for a newer release. When there is one, a notice and a dot on the Settings button offer **Update**,
under About in Settings, which downloads it and restarts Lantern with your tabs and panels as they were. **Update Check** in Settings
turns the daily check off, and **Check For Updates** under About checks at once.

## Command line

`lantern <folder or file>...` opens each in a new tab of the open window, a file in its folder with it selected.

| Option | Effect |
| --- | --- |
| `--replace` | Show the first one in the current tab instead |
| `--split`, `--split=bottom` | Open each in a new panel beside or below the current one |
| `--inspect` | Open the inspector on the file given |
| `--new-window` | Open a window of its own |
| `--help` | List the options |

## AI agents (MCP)

`lantern --mcp` is an [MCP](https://modelcontextprotocol.io) server that lets an agent see what Lantern shows and act in it. Turn on
**Agent Access** in Settings (or `mcp = on` in `Settings.conf`), then add it to your agent, for example in Claude Code:

```sh
claude mcp add lantern -- lantern --mcp
```

Its tools show the current folder, selection, tabs and panels, open paths, select items, run any of Lantern's commands (destructive ones
still ask in the window) and search the drives, bookmarks and recents. It talks to the open window over a channel only your user can
reach.

## Colors from your wallpaper

Lantern can take its colors from your wallpaper through [Matugen](https://github.com/InioX/matugen). In Settings, under Appearance,
**Copy to Edit** any theme: the copy, `Custom1.scheme` in `~/.config/lantern`, is chosen at once. Then get the template:

```sh
mkdir -p ~/.config/matugen/templates
curl -sSL https://raw.githubusercontent.com/sodaqs/lantern/main/Source/Resources/lantern-matugen.conf -o ~/.config/matugen/templates/lantern.conf
```

and point Matugen at that theme's file in `~/.config/matugen/config.toml`:

```toml
[templates.lantern]
input_path = '~/.config/matugen/templates/lantern.conf'
output_path = '~/.config/lantern/Custom1.scheme'
```

Each time Matugen runs, Lantern takes the new colors at once.

## Build

Lantern builds with Clang 19 or later (`-std=c23`).

- **Windows**: install Visual Studio Build Tools with the C++ Clang tools (or [LLVM](https://releases.llvm.org/) on your `PATH`), then
  run `Build.bat release`.
- **Linux**: install `clang`, `pkg-config` and the development packages of `wayland`, `libxkbcommon`, EGL, `freetype2` and
  `fontconfig`, then run `./Build.sh release`. `./Build.sh release install` installs your build for your user.

Add `test` to either command to run the tests. The build goes to `Bin/release`.

## History

Lantern started as a fork of **Filey**, a file manager by Constantine Romakhov. Filey's own repository is no longer available, and
Lantern has since gone its own way, with its own name, look and features. Filey was in turn modeled on
[File Pilot](https://filepilot.tech/) by Vjekoslav Krajačić.

## License

[MIT](LICENSE). The copyright notice of Filey, which Lantern is built on, is kept in `LICENSE`.
