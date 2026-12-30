nanosvg from https://github.com/memononen/nanosvg at `239e102` (zlib license, see `LICENSE.txt`), which draws the SVG files the inspector and the icon views show, and on Linux theme icons where librsvg is missing. Upstream says it is not actively maintained, so what it leaves open is closed here.

Changes, marked `Lantern:` but for the first:

- `nsvg__parseStyle` trims the space and the semicolons after a style without reading past its end.
- Numbers that an `int` or the fixed point cannot hold, NaN too, are clamped rather than converted: an arc's (CVE-2026-88366), a stroke's (CVE-2026-88367) and an edge's (CVE-2026-88368).
- The dashes that lie outside the drawing are passed over (`nsvg__distToShown`), and past `NSVG__MOSTDASHES` and the like a stroke goes on whole: a dash pattern along a line of 1e10 pixels never ended.
- An edge is put among the active ones from where the last one was, rather than from the first, which took minutes for thousands of dashes on one line.
