# 7. The reflection formula, and where its recursion limit comes from

## Context

Mirrors need `trace()` to follow a reflected ray recursively. Three things need deciding: the direction of the reflected ray, how its colour mixes with the surface's own, and how deep the recursion may go before it stops.

- **The direction.** For an incoming direction `D` and a unit surface normal `N`, the standard mirror-reflection formula is `R = D - 2(D.N)N` (the same one used by Scratchapixel and most ray tracer references). It needs no new vector operation beyond `dot`, which `Vector` already had.
- **The mix.** A first version blended the two linearly, `(1 - reflectivity) * local shading + reflectivity * reflected`, until the class's RFC settled the rule. Every group's image must match the client's renders, so the rule is the one those renders show.
- **The recursion limit.** Without one, two facing mirrors would recurse forever. The limit could be a constant in `trace.cpp`, or a value the scene itself carries.

## Decision

`trace()` takes a `depth` parameter (default `0`, so every existing caller keeps compiling). A hit's colour is, as in RFC part 02:

```text
colour × (ambient + n·l) + reflectivity × trace(reflectedRay, scene, depth + 1)
```

- `n·l` is left out where the point is in shadow, or faces away from the sun, so `ambient` alone remains.
- The reflection is added to the surface's own colour, which is not dimmed by `1 - reflectivity`. The sum may go above 1: it is clamped once, when the pixel becomes bytes.
- `reflectedRay` starts just off the surface, along the normal, and goes along `R = D - 2(D.N)N`.
- Past `scene.maxReflections()`, the surface keeps its own colour, `colour × (ambient + n·l)`, and no ray is traced further.

The limit comes from `Scene::maxReflections()`, not a constant. The scene file gives it as `reflections`, and different scenes (a hall of mirrors vs. a single glossy sphere) need different depths.

The client's renders are the evidence:

- A lit point of the polished floor in `set.png` is `(144, 157, 174)`. With this formula, the values before truncation are 144.1, 157.1 and 174.7. The linear blend gives other bytes.
- The RFC's conformance scene `mirror` (`reflections` 1) shows the floor reflecting the ball, and the ball reflecting the floor, but not the floor's reflection. Its check pixels match this formula, and this limit.

## Status

Accepted. It follows RFC part 02 and the client's images, and was agreed by the team. With it, set 1 and the RFC's conformance scenes `shadow`, `mirror`, `mesh` and `obj-forms` match their expected images.

## Consequences

- A polished surface keeps its own lit colour and adds its share of the reflection to it. Only its share of the reflection changes with `reflectivity`.
- A bright mirror can go above 1 before conversion, as on the client's polished teal ball, whose render holds bytes of 255.
- Two mirrors facing each other stop after `scene.maxReflections()` bounces, each keeping its own colour, rather than recursing indefinitely.
- `trace()`'s extra parameter is a default argument, so it doesn't ripple out to `main.cpp` or to code in the other work packages.

## Left out for now

- **A default for `maxReflections` in scene files.** None is needed: RFC part 01 makes `reflections` required. `Scene`'s default of `0` only serves scenes built in code, such as the tests.
