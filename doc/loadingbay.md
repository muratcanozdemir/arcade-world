# Loading Bay: conflict-based search

Robots wait on the west side of a warehouse. Each must reach the ring with its
number on the east side. Aisles are one cell wide, and two robots may neither
share a cell nor pass through each other.

<iframe src="play/arcade/index.html?game=loadingbay&size=16" title="Loading Bay" width="100%" height="860" loading="lazy"></iframe>

Give each robot an order in turn: an arrow, or **Space** to wait. When all have
one, they move together. Your score is the sum of the times at which each arrived
for good. **O** shows the solver's routes, with a small ring where the separate
plans clashed, and **F** swaps between its two methods.

## Why not search everything at once?

Treating the robots as one creature with many legs works, and the tests do it to
check the answer. But each of *k* robots has up to 5 moves, so there are up to
5^*k* joint moves from each of *cells*^*k* places.

## Conflict-based search

Plan each robot alone. If two plans clash, at least one of the two robots must
give way, so make two branches, each forbidding one of them that place at that
time. Taking the cheapest branch first, the first clash-free plan is one of least
total time [1].

```cpp
{{#include ../src/loadingbay.hpp:cbs}}
```

The forbidding is done by rules on each robot:

```cpp
{{#include ../src/loadingbay.hpp:constraints}}
```

Each plan is an A* search in which time is a third axis, guided by the true
distance to the goal.

```cpp
{{#include ../src/loadingbay.hpp:spacetime}}
```

## One at a time

The simpler way is to plan the robots in order, each treating the earlier ones
as moving obstacles [2]. It is quick, but the order decides who is
inconvenienced.

```cpp
{{#include ../src/loadingbay.hpp:priority}}
```

## What it costs

20 warehouses of each size, 3 robots at side 8 and 4 above:

| Side | Total time | Branches | ms | One at a time was dearer | by |
|---|---|---|---|---|---|
| 8 | 26 | 2.4 | 0.02 | 4 times | 2.8 |
| 16 | 75 | 7.2 | 0.6 | 7 times | 2.3 |
| 32 | 158 | 3.5 | 1.0 | 3 times | 1.7 |
| 64 | 325 | 1.8 | 2.3 | 6 times | 12.5 |
| 256 | 1,306 | 1.8 | 74 | 3 times | 16.0 |

The search proved its plan best in all 100.

## Limitations

- The branches can double with every clash. With many robots in tight quarters
  the search would not finish. It stops after 3,000 branches, and the game then
  deals the robots new places.
- Ties between equally cheap plans are not broken in favour of fewer clashes.
- A fleet of four is small.

## Exercises

**1.** Why are swaps checked as well as shared cells?

<details>
<summary>Solution</summary>

Two robots exchanging cells are never in one cell at any tick, yet they would
have to drive through each other.

</details>

**2.** Why is it safe to split a clash into only two branches?

<details>
<summary>Solution</summary>

In any clash-free plan at least one of the two robots is not in that place at
that time, so the plan survives in at least one branch.

</details>

## References

1. G. Sharon, R. Stern, A. Felner and N. R. Sturtevant, "Conflict-based search
   for optimal multi-agent pathfinding", *Artificial Intelligence*, vol. 219,
   pp. 40–66, 2015.
   [doi:10.1016/j.artint.2014.11.006](https://doi.org/10.1016/j.artint.2014.11.006)
2. M. Erdmann and T. Lozano-Pérez, "On multiple moving objects",
   *Algorithmica*, vol. 2, pp. 477–521, 1987.
   [doi:10.1007/BF01840371](https://doi.org/10.1007/BF01840371)
