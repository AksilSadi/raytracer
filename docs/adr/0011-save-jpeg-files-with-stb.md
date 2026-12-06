# 0011: Save JPEG files with stb

## Context

The screening room's preview tool opens JPEG files. The renderer already
hands an RGB image to an `ImageSaver`. LodePNG implements the PNG saver, so
JPEG needs its own encoder behind the same interface.

## Decision

Use [stb_image_write](https://github.com/nothings/stb/blob/f0569113c93ad095470c54bf34a17b36646bbbb5/stb_image_write.h)
in `JpegSaver`. Fetch stb with CMake and pin it to commit
`f0569113c93ad095470c54bf34a17b36646bbbb5`. The round-trip test decodes
the file with the separate `stb_image` decoder from the same revision.

## Status

Proposed

## Consequences

The single-header writer compiles with the existing C++ toolchain. JPEG is
lossy, so the test checks dimensions and compares decoded colours with a
tolerance. The PNG saver still uses LodePNG.

[libjpeg-turbo](https://libjpeg-turbo.org/Documentation/Documentation) offers
SIMD acceleration and more codec controls, with a separate compiled library
to build or install. The stb writer is sufficient for the preview and keeps
the Dev Container setup small.
