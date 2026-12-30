The decoder of Zstandard 1.6.0 from https://github.com/facebook/zstd (`916e8e7`, BSD, see `LICENSE`) as one file, which decompresses the zstd frames of compressed .blend files for the inspector's model previews.

It is made by zstd's own script and unchanged. To update it, run in `build/single_file_libs` of a release's source:

```text
python combine.py -r ../../lib -x legacy/zstd_legacy.h -o zstddeclib.c zstddeclib-in.c
```
