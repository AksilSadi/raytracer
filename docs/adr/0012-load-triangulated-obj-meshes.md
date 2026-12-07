# 0012: Load triangulated OBJ meshes

## Context

The partner studios export models made of triangles. An OBJ face refers to
vertex positions by number and can also refer to texture coordinates and
normals. The renderer already has triangles, geometric normals and its own
materials. [Wavefront OBJ specification](https://www.martinreddy.net/gfx/3d/OBJ.spec)

## Decision

Use the C++ standard library to read position records (`v`) and triangular
face records (`f`). Accept one-based position indices and negative indices
relative to the vertices defined so far. Skip texture coordinates, imported
normals, groups and material directives. Keep the vertex order and use the
material supplied by the caller for every triangle.

Each import becomes one `TriangleMesh`, a `Shape` that owns its triangles and
returns the nearest hit among them.

## Status

Proposed

## Consequences

The reader covers triangulated exports with no new dependency. Faces with
other vertex counts and invalid position indices are reported with their
line numbers. Exporters must triangulate polygons before loading them here.

[TinyObjLoader](https://github.com/tinyobjloader/tinyobjloader) offers material
loading and polygon triangulation. That option is worth revisiting if the
client needs more of the format than the current geometry-only import.
