PlutoSVG from https://github.com/sammycage/plutosvg at `fd8a080` (version 0.0.8, MIT, see `LICENSE`), which draws the SVG files the inspector and the icon views show, and on Linux theme icons where librsvg is missing. It draws with `Lib/plutovg`; see its README for how both are included. Text, masks and filters are left out by it.

Changes, marked `Lantern:`:

- Clip paths, which 0.0.8 names but does not draw: `clip-path` on shapes, pictures, groups, uses and nested drawings, in either units, with a clip path's own `clip-path` and `clip-rule` (`apply_clip_path`).
- Style elements: rules by tag, id and class, by how close they are and what is marked important; selectors of other kinds and at-rules are passed over (`parse_style_element`). A `style` attribute wins over the element's other attributes wherever it stands.
- `a` and `switch` are drawn as groups, processing instructions of any kind are passed over, names may hold characters past ASCII, and `url()` its quotes.
- A picture's data may be of any kind the platform reads.
- Nesting is limited for uses and clip paths as for groups, both as they are read and as they are drawn, and a use of what holds it draws nothing: it never ended. What the lookups cost is told through `PLUTOVG_SPEND`.
- A stop of a gradient does not lie before the one ahead of it.
