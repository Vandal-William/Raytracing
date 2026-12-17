# 7. The reflection formula, and where its recursion limit comes from

## Context

Mirrors need `trace()` to follow a reflected ray recursively. Two things need deciding: the formula for the reflected ray, and how deep the recursion is allowed to go before it stops.

- **The formula.** For an incoming direction `D` and a unit surface normal `N`, the standard mirror-reflection formula is `R = D - 2(D.N)N` (the same one used by Scratchapixel and most ray tracer references). It needs no new vector operation beyond `dot`, which `Vector` already had.
- **The recursion limit.** Without one, two facing mirrors would recurse forever. The limit could be a constant in `trace.cpp`, or a value the scene itself carries.

## Decision

`trace()` takes a `depth` parameter (default `0`, so every existing caller keeps compiling). For a hit whose `material.reflectivity() > 0`, it blends `(1 - reflectivity) * local shading` with `reflectivity * trace(reflectedRay, scene, depth + 1)`, where `reflectedRay` uses `R = D - 2(D.N)N`. Past `scene.maxReflections()`, it returns `scene.background()` instead of recursing further.

The limit comes from `Scene::maxReflections()`, not a constant: different scenes (a hall of mirrors vs. a single glossy sphere) need different depths, and the caller who builds the scene is better placed to choose than a hard-coded number in `trace.cpp`.

## Status

Proposed — the default of `0` keeps today's scenes unchanged, but the actual value scenes should use is not ours to fix alone. It needs to be aligned with the class's common RFC on rendering rules before it's treated as settled.

## Consequences

- A fully reflective surface (`reflectivity = 1`) shows exactly what its reflected ray sees, with no local shading mixed in.
- An intermediate `reflectivity` blends local shading and the reflected colour linearly; a scene can still tune this per material.
- Two mirrors facing each other terminate after `scene.maxReflections()` bounces, falling back to the background colour rather than recursing indefinitely.
- `trace()`'s extra parameter is a default argument, so it doesn't ripple out to `main.cpp` or to code in the other two work packages.

## Left out for now

- **The actual numeric default for `maxReflections`.** `Scene`'s default is `0` (no reflections at all) purely so existing single-argument scenes render exactly as before. A sensible non-zero default for real scenes should wait for the class's RFC on rendering rules, not be decided unilaterally here.
