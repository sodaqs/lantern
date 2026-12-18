# Changelog

Every release of Lantern is described here, newest first. A release's notes on GitHub are its section of this file.

## [0.1.0] - 2026-12-18

The first release of Lantern, a fast, good-looking file manager for Windows and Linux. Lantern is built on Filey, the MIT-licensed
file manager by Constantine Romakhov, renamed and given a new look.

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

[0.1.0]: https://github.com/sodaqs/lantern/releases/tag/v0.1.0
