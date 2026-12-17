# 7. Read scene files as JSON with nlohmann/json

## Context

The client gives us scenes as JSON files (`client/set-1/set.json`): the image size, the camera, the
sun, and a list of objects. Until now `main` built its scene in hard-coded C++, so rendering a new
scene meant recompiling. We need to parse JSON, and we would rather not write a parser ourselves:
JSON has escapes, numbers in exponent form, and nesting, and getting those wrong would be a bug in
the scene we render rather than an obvious failure.

We compared four options:

- **Writing our own parser.** No dependency, but the full grammar is real work, and the failure mode
  is a silently misread scene. Nothing in the project needs JSON to be fast or special.
- **RapidJSON.** Very fast, header-only. Its API is a SAX/DOM pair built on `rapidjson::Value` with
  explicit `IsDouble()`/`GetDouble()` checks and its own allocator, which is more machinery than the
  rest of our code uses, and it is not in our Docker image.
- **jsoncpp.** A C++ library with a simple `Json::Value`, but it builds as a separate library, and
  its recommended use is through a `JsonCpp::JsonCpp` CMake target plus a build of its own sources.
- **nlohmann/json.** A single header under the MIT licence, with no dependencies. Its API is in C++
  and reads like the standard containers we already use: `data["image"]["width"].get<int>()`, and
  iterating an array with a range `for`. Unlike LodePNG and `stb`, it has tagged releases and ships a
  CMake package, so `FetchContent` can pin a version rather than a commit.

## Decision

We will read scene files with nlohmann/json, pinned to release `v3.11.3` with `FetchContent`, like
Catch2. It is header-only, so there is no library to build; we link its `nlohmann_json::nlohmann_json`
target for the include path.

Only `src/io/scene_loader.cpp` includes `nlohmann/json.hpp`. It turns a file into a `LoadedScene`
(a `Camera`, a `Scene`, and the image size), so the rest of the code never sees JSON: `Camera`,
`Scene` and the shapes keep taking plain C++ values. Changing library or file format means changing
one file.

## Status

Accepted

## Consequences

- The client can hand us a scene file and we render it without recompiling.
- `main` takes the scene file's path as a command-line argument, so one binary renders any scene. The
  `controller` executable planned later can take the same path.
- nlohmann/json has releases, so we pin a version tag, not a commit like LodePNG and `stb`. Upgrading
  it is a one-line change.
- The first configure needs internet access to download it, as it already does for Catch2, LodePNG
  and `stb`.
- `nlohmann/json.hpp` is a large header and is slower to compile than the others. Only one `.cpp`
  includes it, so the cost stays in one translation unit.
- A malformed or incomplete scene file is a run-time error, not a compile error. `loadScene` throws
  `std::runtime_error` with the path and the missing field, and `main` reports it and exits non-zero.
- The rest of the code does not include `nlohmann/json.hpp`. Supporting another scene format means
  another loader behind the same `LoadedScene`, and no change to the code that calls it.

## Left out for now

- **A schema version in the scene file.** The client's file has no version field. Worth adding once
  the format changes in a way we have to stay compatible with.
- **Defaults for missing fields.** Every field the client documents is required, so a typo is an
  error rather than a silently different picture. Worth revisiting if the client starts sending
  partial scenes.
