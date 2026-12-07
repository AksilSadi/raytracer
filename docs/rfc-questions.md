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
