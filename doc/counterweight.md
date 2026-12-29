# Counterweight: rigid bodies

Build a tower at each end of a seesaw, up to both flags, and leave the beam
level.

<iframe src="play/arcade/index.html?game=counterweight" title="Counterweight" width="100%" height="860" loading="lazy"></iframe>

Arrows move the crane, **T** turns the next crate, **Space** lowers it. **O**
shows where the boxes touch and how hard each point pushes. **F** turns warm
starting off.

## Where do two boxes touch?

Two convex shapes are apart if some line separates them. For boxes it is enough
to try the lines along the eight faces [1].

```cpp
{{#include ../src/rigid.hpp:sat}}
```

If none does, the face with the least overlap is where they meet. Cutting the
other box's nearest edge to the width of that face gives up to two contact
points [2].

```cpp
{{#include ../src/rigid.hpp:clip}}
```

## Impulses, one at a time

At each contact, change both velocities just enough that the boxes stop
approaching, and then that they stop sliding. Solving one contact disturbs the
others, so go round them many times [3].

```cpp
{{#include ../src/rigid.hpp:impulse}}
```

Friction and turning fall out of the same few lines. A crate set down off centre
pushes unevenly on its two points, and that is all that tipping is.

## Warm starting

```cpp
{{#include ../src/rigid.hpp:warm}}
```

A tower of unit boxes, ten seconds after it was built. Sag is how far the top
has dropped, in box heights; a tower that has fallen shows nearly its whole
height.

| Boxes | Passes a step | Warm start: sag | Cold start: sag |
|---|---|---|---|
| 6 | 5 | 0.01 | 5.00 |
| 6 | 20 | 0.00 | 0.06 |
| 10 | 20 | 0.01 | 9.01 |
| 16 | 20 | 0.02 | 15.01 |
| 16 | 80 | 0.01 | 3.64 |

With 20 passes, a step with 16 boxes took 0.06 ms, warm or cold. Remembering
last step's impulses is nearly free and worth far more than extra passes.

## Can it be won?

Crates come in pairs, the big pair first. Lowering the two of each pair at the
two flags won 20 of 20 games.

## Limitations

- Only boxes, and only one friction coefficient.
- Contacts are found once a step. A fast, thin box could pass through another.
- Sunk depth is corrected by adding speed, which adds a little energy.

## Exercises

**1.** Why is the total impulse at a contact clamped, and not each correction?

<details>
<summary>Solution</summary>

A later pass may find that an earlier one pushed too hard and take some back.
That is allowed as long as the total still pushes.

</details>

**2.** The beam rests on a block four cells wide. What would a narrow pivot do to
the game?

<details>
<summary>Solution</summary>

Any weight at one end would tip the beam, since nothing would resist it but an
equal weight already at the other.

</details>

## References

1. S. Gottschalk, M. C. Lin and D. Manocha, "OBBTree: a hierarchical structure
   for rapid interference detection", *SIGGRAPH*, pp. 171–180, 1996.
   [doi:10.1145/237170.237244](https://doi.org/10.1145/237170.237244)
2. E. Catto, "Fast and simple physics using sequential impulses", *Game
   Developers Conference*, 2006.
3. E. Catto, "Iterative dynamics with temporal coherence", *Game Developers
   Conference*, 2005.
