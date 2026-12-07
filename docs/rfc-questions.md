# Questions for the class RFC

## Mirrors

- How should reflectivity and base colour combine? Should base colour also
  tint the reflected light?
- How many reflections should a renderer follow, and what should it return
  when it reaches that limit?

The current renderer uses `(1 - reflectivity) * diffuse + reflectivity * reflected`
with an untinted reflection. A reflected ray that misses returns the scene's
background colour, which defaults to black. After five reflections, the final
hit contributes its diffuse share only.

## Scene files

- Which camera, light, material and shape fields should all groups accept?
- Should OBJ paths always be resolved relative to the scene file, and how
  should the controller identify those assets to its workers?

The local example uses `camera`, `image`, `toLight`, `background` and
`shapes` at the top level, and resolves relative OBJ paths from the
directory containing the JSON file.

## Demo timing

`time make run` took 13.399 seconds of wall time in the Dev Container with
an existing build, including CMake configuration and build checks. The demo
renders 400 × 300 pixels (120,000) and contains seven triangles (one standalone
triangle and six in the OBJ pyramid).

The client's set and `set.png` are pending, so this measurement is for the demo.
