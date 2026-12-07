# 0013: Read scene files with nlohmann/json

## Context

Artists need to change the camera and objects without rebuilding the
renderer. A scene file needs nested records for the camera, image size,
lights, shapes and materials. JSON represents those records and arrays in
plain text.

## Decision

Use [nlohmann/json](https://json.nlohmann.me/integration/cmake/) v3.12.0,
fetched by CMake. The scene loader uses checked field access and converts
JSON data into the project's existing camera and scene types. The library
stays private to the loader.

## Status

Proposed

## Consequences

The project's Dev Container can build the loader with its existing C++
toolchain. The loader can report syntax errors and invalid scene values
before rendering starts.

[RapidJSON](https://rapidjson.org/md_doc_tutorial.html) also provides a
header-only DOM API, with explicit type checks before reading values.
Scene files are read once before rendering. For this job, the checked
access and exception diagnostics of nlohmann/json make the loader
simpler to read and test than the added control over parsing would.
