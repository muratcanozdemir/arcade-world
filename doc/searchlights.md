# Searchlights: visibility polygons

Get from one corner of a yard to the other without being seen. After each of
your moves every lamp turns an eighth of a circle.

<iframe src="play/arcade/index.html?game=searchlights&size=16" title="Searchlights" width="100%" height="860" loading="lazy"></iframe>

Arrows move, **Space** waits. **O** shades what will be lit after your next move.
**F** draws each lamp's light as a shape instead of by cells.

## Can it see you?

A cell is lit if its centre is in reach, within the cone, and no wall crosses the
line to it.

```cpp
{{#include ../src/searchlights.hpp:sight}}
```

```cpp
{{#include ../src/searchlights.hpp:lamp}}
```

## The whole lit shape

Testing cell by cell does not give the outline. The outline changes direction
only where a line from the lamp passes the end of a wall. So cast a ray just to
each side of every end, sort the rays by angle, and join where they stop. This
is the visibility polygon [1].

```cpp
{{#include ../src/searchlights.hpp:polygon}}
```

The tests check that the two methods agree on which cell centres are lit, on
200 random yards.

## Where the lamps stand

How few guards can watch a whole gallery? For a room with *n* corners, *n*/3
rounded down is always enough [2]. Finding the fewest for a given room is hard,
so the game is greedy.

```cpp
{{#include ../src/searchlights.hpp:cover}}
```

## A way through

The lamps repeat every eight turns. So a cell together with the turn modulo
eight says everything, and a breadth-first search over those pairs finds the
shortest unseen way. Where there is none, lamps are put out until there is.

```cpp
{{#include ../src/searchlights.hpp:route}}
```

## What it costs

Means of 20 yards:

| Side | Lamps | Turns across | ms to build | ms for every polygon |
|---|---|---|---|---|
| 16 | 4.2 | 35 | 1.2 | 0.05 |
| 32 | 21 | 80 | 8.5 | 0.24 |
| 64 | 80 | 169 | 110 | 0.96 |

## Can it be won?

Walking straight for the far corner got there in 4 of 20 yards of side 16.

## Limitations

- You are seen only where you stop, not on the way there.
- The round edge of a cone is drawn as short straight lines.
- Each ray is tried against every nearby wall. A sweep that keeps the walls in
  order of distance does better with many of them [1].
- The greedy choice looks at 24 places for each lamp, not at all of them.

## Exercises

**1.** Why two rays for each end of a wall, one on each side?

<details>
<summary>Solution</summary>

One stops on the wall, the other passes it and carries on to what is behind.
Together they give both corners of the step in the outline.

</details>

**2.** Why is the search over cells and phases, not cells alone?

<details>
<summary>Solution</summary>

A cell that is lit now may be dark next turn. Waiting can be the only way, and a
search that visits each cell once would never wait.

</details>

## References

1. S. Suri and J. O'Rourke, "Worst-case optimal algorithms for constructing
   visibility polygons with holes", *Proceedings of the Second Annual Symposium
   on Computational Geometry*, pp. 14–23, 1986.
   [doi:10.1145/10515.10517](https://doi.org/10.1145/10515.10517)
2. V. Chvátal, "A combinatorial theorem in plane geometry", *Journal of
   Combinatorial Theory, Series B*, vol. 18, pp. 39–41, 1975.
   [doi:10.1016/0095-8956(75)90061-1](https://doi.org/10.1016/0095-8956%2875%2990061-1)
