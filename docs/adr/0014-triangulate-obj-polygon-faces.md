# 0014: Triangulate polygon faces in OBJ meshes

## Context

The official Set 1 cube is exported as six quadrilateral OBJ faces, while
ADR 0012 currently limits the loader to triangular faces. The cube cannot be
loaded without either changing the asset or extending the importer.

## Decision

Extend the existing OBJ loader to split polygon faces into triangles using a
fan from the first vertex, preserving the vertex order. This supports the
convex polygon faces in the partner models without adding a dependency.

## Status

Proposed

## Consequences

Triangular and convex polygonal faces can be loaded by the same code. Fan
triangulation is not suitable for concave polygons; use an OBJ importer with
polygon triangulation if partner assets require them.
