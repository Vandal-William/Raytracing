# 7. OBJ loader supports only vertices and faces, with fan triangulation

## Context

The client's scene files include `.obj` models (a monkey with 967 triangular faces, a cube with 6 quadrangular faces). We need to load them into our ray tracer, which works with `Triangle` objects that compute their own flat normal from their three vertices.

The OBJ format supports many features: vertex positions (`v`), texture coordinates (`vt`), vertex normals (`vn`), faces (`f`), groups, materials, and more. We need to decide which subset to implement.

We also need to handle faces with more than 3 vertices, since the cube's faces are quads (4 vertices each).

## Decision

The OBJ loader (`loadObjAsTriangles`) parses only two line types:

- **`v` lines** — vertex positions (x, y, z).
- **`f` lines** — faces, reading only the vertex index from each `i/j/k` token (texture and normal indices after `/` are ignored).

All other lines (comments, `vt`, `vn`, `g`, `mtllib`, etc.) are silently skipped.

Faces with N ≥ 3 vertices are triangulated using **fan triangulation**: vertex 0 is the pivot, and the face produces N − 2 triangles (0-1-2, 0-2-3, …, 0-(N−2)-(N−1)). This handles both triangular (N = 3, one triangle) and quadrangular (N = 4, two triangles) faces with no special-casing.

Texture coordinates and vertex normals are ignored because `Triangle` already computes its own flat normal from the cross product of its edges. Smooth shading would need per-vertex normals, but the ray tracer uses only flat shading for now.

## Status

Accepted

## Consequences

- The loader handles both the monkey (triangular faces) and the cube (quad faces) with the same generic code path.
- Fan triangulation is correct for convex faces, which covers all standard OBJ files from modelling tools. Non-convex faces would need ear-clipping, but that is not needed for our scene files.
- Ignoring `vt`/`vn` means no UV mapping or smooth-shaded normals. Worth adding once the material system supports textures or smooth shading.
- The loader is a free function returning `vector<Triangle>`, not a class with state. This keeps it simple and testable.

## Left out for now

- **Smooth shading** via `vn` normals. Worth it once materials or the renderer support interpolated normals.
- **Texture mapping** via `vt` coordinates. Worth it once materials support texture lookups.
- **Material files** (`.mtl` / `mtllib`). The loader assigns a single material to all triangles; per-face materials would need `.mtl` parsing.
