# Bonk: Wilson's mazes

There is a maze between you and the green flag, and you cannot see it. A wall
appears when you walk into it. Each new one costs a bump, and you have a limited
nose.

<iframe src="play/arcade/index.html?game=bonk&size=16" title="Bonk" width="100%" height="860" loading="lazy"></iframe>

**O** pauses the game and builds another maze in front of you.

## A maze is a spanning tree

A *perfect* maze has exactly one route between any two cells. Think of cells as
points and passages as links: the passages then form a spanning tree of the
grid. Making a maze means choosing a tree.

Common methods, such as a random depth-first walk, favour some shapes of tree
over others. Wilson's algorithm picks every spanning tree with the same
probability [1].

## Loop-erased random walks

Start with one cell in the maze. From any cell outside it, walk at random until
you hit the maze. Wherever the walk crossed itself, forget the loop. Add what is
left to the maze, and repeat.

The code never stores the walk. Each cell remembers only the direction it was
**last** left by, so a loop is erased by being overwritten. Following those
directions from the start of the walk gives the loop-free path.

```cpp
{{#include ../src/maze.hpp:wilson}}
```

## The game

```cpp
{{#include ../src/games.hpp:bonk}}
```

The flag is put in the cell furthest from you by the route through the maze.

## What it costs

Steps of the random walk, as a mean over 20 mazes:

| Side | Cells | Steps | ms |
|---|---|---|---|
| 16 | 256 | 1,231 | 0.01 |
| 64 | 4,096 | 27,850 | 0.29 |
| 256 | 65,536 | 703,725 | 4.93 |

The first walk is the slow one: it wanders until it finds a single cell. Later
walks have an ever larger target.

## Is it fair?

You have 6 bumps for every 10 cells. A simple player that searches depth first,
trying the direction of the flag first, won 18 of 20 mazes of side 16 and all 20
of side 64.

## Limitations

- A perfect maze has no loops, so there is never a second way round.
- The bump budget is a fixed share of the cells, not worked out from the maze you
  were dealt. Some mazes are much crueller than others.

## Exercises

**1.** A 16 by 16 world has 480 possible inner walls. How many stand in a perfect
maze?

<details>
<summary>Solution</summary>

A spanning tree of 256 points has 255 links, so 255 walls are removed and 225
remain.

</details>

**2.** Why may the walk not simply stop at the first cell it has already visited
on this walk?

<details>
<summary>Solution</summary>

It would no longer give every tree the same chance, and it could end in a path
joined to nothing. Only reaching the maze ends a walk.

</details>

## References

1. D. B. Wilson, "Generating random spanning trees more quickly than the cover
   time", *Proceedings of the 28th ACM Symposium on Theory of Computing*,
   pp. 296–303, 1996. [doi:10.1145/237814.237880](https://doi.org/10.1145/237814.237880)
