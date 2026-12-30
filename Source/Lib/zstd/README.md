The Zstandard educational decoder from https://github.com/facebook/zstd/tree/9943ea1f2693dc150750b9b90ab728544431091d/doc/educational_decoder (after v1.6.0; BSD, see `LICENSE`), which decompresses the zstd frames of compressed .blend files for the inspector's model previews.

One change: errors jump back through `zstd_error_jump`, which the caller sets with `setjmp`, instead of calling `exit(1)`.
