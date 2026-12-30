The parts of PlutoVG that PlutoSVG draws with, from https://github.com/sammycage/plutovg at `e37550c` (version 1.3.3, MIT, see `LICENSE`; the rasterizer and the stroker in the `ft-` files are FreeType's, see `FTL.TXT`). `Platform/PlatformSvg.c` includes them all into one file, with every function static and its own memory functions, which count and end a drawing that takes too much.

Left out are `plutovg-font.c` with its stb_truetype, and the reading and writing of picture files with its stb_image and stb_image_write, whose place `P_LoadImageBytes` takes.

Changes, marked `Lantern:` where they are not plain cuts:

- What takes time tells how much through `PLUTOVG_SPEND`, so that whoever draws can stop it.
- FreeType's fixed-point types have 64 bits on Windows too, as on Linux: in 32 the products of a curve from about 180 pixels up overflowed.
- Numbers that an `int` or the fixed point cannot hold, NaN too, are clamped rather than converted: a path's, a stroke's, a gradient's and a picture's. An arc whose radii overflow is a line to its end.
- Dashes are made at the size they are drawn at, as in a small drawing shown large they were coarse, in doubles, and only where they show: along a line of 1e10 units they never ended.
- A gradient's color past two stops at one place starts from the second's, not from the one before.
- `plutovg_span_buffer_unite` joins the shapes of a clip path.
- Counts of references are plain numbers, as a drawing stays on one thread.
