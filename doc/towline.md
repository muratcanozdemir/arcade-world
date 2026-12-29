# Tow Line: Verlet integration

Drag a load on a rope to the pad. Posts catch the rope, the load swings wide at
corners, and it must not go into the water.

<iframe src="play/arcade/index.html?game=towline&size=16" title="Tow Line" width="100%" height="860" loading="lazy"></iframe>

Arrows drive; hold one to keep going. **O** shows each bead and where it is
heading. **F** cuts the solver to one pass a step, which turns the rope to
elastic.

## Motion without velocity

The rope is 16 links. Each bead keeps its position now and the one before, and
the difference stands for its velocity [1].

```cpp
{{#include ../src/towline.hpp:verlet}}
```

## Constraints

After the beads coast, some links are too long and some beads are inside posts.
Put each right in turn. Putting one right upsets its neighbours, so go round
again, many times. Because velocity is only the difference of positions, a bead
that was moved has had its velocity corrected too [2].

```cpp
{{#include ../src/towline.hpp:solve}}
```

```cpp
{{#include ../src/towline.hpp:collide}}
```

## How many passes?

Ten yards driven at random. The length is a share of what the rope should be.

| Passes | Longest | Mean | ms a tick |
|---|---|---|---|
| 1 | 2.90 | 1.37 | 0.001 |
| 12 | 1.25 | 1.00 | 0.005 |
| 40 | 1.08 | 0.98 | 0.016 |
| 80 | 1.04 | 0.97 | 0.031 |

A correction moves only one link along the rope in a pass, and the heavy load
gives way little, so a snagged rope needs many passes. The game uses 80.

## Can it be won?

A yard is kept only if a driver that stays away from posts and water, and goes
on past the pad, delivers the load. That driver won 20 of 20. One taking the
shortest way past the pad won 0 of 20.

## Limitations

- Only beads collide, not the links between them. A link can clip the edge of a
  post.
- The rope goes over water freely. Only the load can sink.
- The posts are round and the pools are square.

## Exercises

**1.** Why is a short link left alone?

<details>
<summary>Solution</summary>

A rope pulls and does not push. Lengthening short links would make it a rod.

</details>

**2.** What does the factor in `drift` do?

<details>
<summary>Solution</summary>

It stands for friction with the ground. At 1 a bead would slide for ever; at 0
it would stop as soon as it was let go.

</details>

## References

1. L. Verlet, "Computer 'experiments' on classical fluids. I. Thermodynamical
   properties of Lennard-Jones molecules", *Physical Review*, vol. 159,
   pp. 98–103, 1967.
   [doi:10.1103/PhysRev.159.98](https://doi.org/10.1103/PhysRev.159.98)
2. T. Jakobsen, "Advanced character physics", *Game Developers Conference*, 2001.
