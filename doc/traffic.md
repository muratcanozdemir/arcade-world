# Traffic Jam: A* and flow fields

Red cars drive towards you at half your speed. You cannot touch them. Two cars in
one cell become a wreck, and so does a car that drives into a wreck. Wreck them
all.

<iframe src="play/arcade/index.html?game=traffic&size=32" title="Traffic Jam" width="100%" height="860" loading="lazy"></iframe>

Click the game, then use the arrows. **O** draws the search, and **F** changes
the way the cars find you.

## One search per car

A* looks for a shortest path from a car to you. It settles cells in order of the
steps taken so far plus an estimate of the steps left [1]. On a grid the
Manhattan distance never overestimates, so the first path to reach you is a
shortest one.

```cpp
{{#include ../src/path.hpp:astar}}
```

Many cells tie on that sum. Preferring the one further from the start makes the
search run towards you instead of widening everywhere.

## One search for all of them

Turn the problem round: search outwards from **you** once, and note every cell's
distance. A car then steps to any neighbour that is one closer. This is
breadth-first search [2], and the table of distances is called a flow field.

```cpp
{{#include ../src/path.hpp:flow}}
```

## The game

```cpp
{{#include ../src/games.hpp:traffic}}
```

```cpp
{{#include ../src/games.hpp:crash}}
```

The cars plan as if the others and the wrecks were not there. That is what makes
them crash.

## What it costs

Cells settled, and milliseconds, to plan one tick on the worlds that the game
itself makes:

| World | Cars | A*: cells | A*: ms | Flow field: cells | Flow field: ms |
|---|---|---|---|---|---|
| 32 | 8 | 183 | 0.08 | 1,024 | 0.03 |
| 128 | 1 | 173 | 0.09 | 16,384 | 0.44 |
| 128 | 8 | 1,095 | 0.24 | 16,384 | 0.30 |
| 128 | 60 | 13,393 | 1.79 | 16,384 | 0.28 |
| 256 | 8 | 5,281 | 0.83 | 65,536 | 1.02 |
| 256 | 60 | 37,000 | 4.77 | 65,536 | 1.05 |

The flow field's cost does not depend on the number of cars. A*'s grows with
each one. In these open worlds the estimate is so good that A* settles far fewer
cells, yet a cell costs it more, because of the priority queue: at 60 cars on a
side of 128 it settles fewer cells and takes six times as long.

## Limitations

- The cars all take the same kind of shortest path, with ties broken in a fixed
  order. Clever play can exploit that, which is the game, but it is not how
  several hunters would cooperate.
- A world has at most 60 cars.
- The flow field covers the whole world even when every car is near.

## Exercises

**1.** With one car, which method should you choose?

<details>
<summary>Solution</summary>

A*. It looks only at cells towards you, while the flow field visits every cell
that can be reached.

</details>

**2.** What would A* do with an estimate of zero?

<details>
<summary>Solution</summary>

It would become Dijkstra's algorithm, which with steps of equal cost settles
cells in the order that breadth-first search does, give or take ties. The paths
stay shortest and many more cells are settled.

</details>

## References

1. P. E. Hart, N. J. Nilsson and B. Raphael, "A formal basis for the heuristic
   determination of minimum cost paths", *IEEE Transactions on Systems Science
   and Cybernetics*, vol. 4, no. 2, pp. 100–107, 1968.
   [doi:10.1109/TSSC.1968.300136](https://doi.org/10.1109/TSSC.1968.300136)
2. E. F. Moore, "The shortest path through a maze", *Proceedings of the
   International Symposium on the Theory of Switching*, pp. 285–292, Harvard
   University Press, 1959.
