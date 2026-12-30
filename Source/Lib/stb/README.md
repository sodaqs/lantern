stb_image and stb_image_write from https://github.com/nothings/stb (public domain or MIT, see the end of each file), unchanged:

- `stb_image.h` is 2.34 with the fixes made after it, the `dev` branch at `593e3c2`. The released 2.34 (`master` at `2186693`) loses the last squares of progressive JPEGs, so go back to `master` only once a release has those fixes.
- `stb_image_write.h` is 1.19, `master` at `2186693`.

On Linux it reads every picture but SVG, and writes the thumbnails; on Windows it reads Targa and Photoshop pictures. Its zlib decoder reads FBX arrays and zip files on both.
