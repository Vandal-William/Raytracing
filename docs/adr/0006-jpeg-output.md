# 6. Save images as JPEG with stb_image_write

## Context

The client's screening room only opens JPEG files. We need a library to write them, and one to read one back in our test (`PngSaver`'s test reads its file back with LodePNG the same way).

We compared three options:

- **libjpeg-turbo.** The reference library, in C, with no single-call API: it needs a `jpeg_compress_struct`, a manual scanline loop, and error-handling callbacks. It is not in our Docker image.
- **Writing our own encoder.** JPEG's DCT and Huffman coding are much more work than PNG's zlib framing; not worth it for this project.
- **stb_image_write.** A single public-domain header (`stb_image_write.h`), from the same `stb` repository as `stb_image.h`, which reads images back. One call, `stbi_write_jpg`, writes a JPEG from raw RGB bytes; one call, `stbi_load`, reads one back. Both are plain C with raw pointers, like our PNG comparison noted for the same family of headers.

## Decision

We will save images with `stb_image_write`'s `stbi_write_jpg`, and read them back in tests with `stb_image`'s `stbi_load`. CMake downloads both from the `stb` repository with `FetchContent`, pinned to a commit, like LodePNG, because `stb` has no releases either. They are header-only, so there is no library to build: we expose them as an `INTERFACE` target for their include path.

Only `src/output/` includes `stb_image_write.h`, behind our own interface `ImageSaver`, next to `PngSaver`. Changing format again means writing one more class.

## Status

Accepted

## Consequences

- The client can open our images in their screening room's JPEG-only preview tool.
- `stb_image_write.h` and `stb_image.h` are single headers with no dependencies, not added to our Docker image: CMake downloads them.
- The first configure needs internet access to download `stb`, as it already does for LodePNG and Catch2.
- `stb` has no releases, so we pin a commit. Upgrading it is a manual change to the pinned commit.
- JPEG is lossy: unlike the PNG test, which checks bytes are exactly equal, the JPEG test checks a read-back colour is close to the one saved, not identical to it.
- The rest of the code does not include `stb_image_write.h`. Changing library or format means a new class behind `ImageSaver`, and no change to the code that calls it.

## Left out for now

- **Choosing JPEG quality per call.** `JpegSaver` always asks for a fixed, high quality. Worth exposing once a caller needs to trade file size for quality.
