# Lockdown: minimum cuts

A crew waits in the four corners. Before they move, seal the vault in the middle.
You carry one barricade more than is strictly needed, and there are many wrong
places to put them.

<iframe src="play/arcade/index.html?game=lockdown&size=16" title="Lockdown" width="100%" height="860" loading="lazy"></iframe>

Arrows walk, one turn each. **Space** places a barricade where you stand, or
lifts it. **O** shows the flow and a smallest cut.

## Flow and cut

Picture water poured into the vault, draining to the crew, with each cell able to
pass one unit. However much gets through, at least that many barricades are
needed, since each can stop only one unit. Ford and Fulkerson showed that the
bound is met: the largest flow equals the smallest cut [1].

## Dinic's algorithm

Flow is added along paths until none is left. A path may also push back along
earlier flow, which is how a poor first choice is undone. Dinic's method labels
the nodes by their distance from the source, uses up every shortest path at
once, and then labels again [2].

```cpp
{{#include ../src/lockdown.hpp:dinic}}
```

## Cutting cells, not passages

A barricade fills a cell. The theorem as stated cuts edges, so each cell becomes
two nodes, a way in and a way out, joined by one edge of capacity one. Passages
between cells are given more capacity than could ever be used, so only cells can
be cut.

```cpp
{{#include ../src/lockdown.hpp:cut}}
```

## What it costs

The world is a maze with about a tenth as many walls knocked out as it has cells.
Means of 20 maps:

| Side | Barricades needed | ms |
|---|---|---|
| 16 | 3.0 | 0.08 |
| 64 | 4.2 | 1.75 |
| 256 | 4.1 | 32 |

## Can it be won?

A player that builds the cut shown, nearest cell first, won all 20 games of side
16. The time allowed is half as long again as that walk, plus one side of the
world.

## Limitations

- There are often several smallest cuts. The one shown lies nearest the vault.
- The crew does not move until the time is up.
- The vault's own walls bound how large the cut can be, so large worlds are not
  much harder to cut, only longer to walk.

## Exercises

**1.** Why can a cell not be split if it belongs to the vault?

<details>
<summary>Solution</summary>

It can be split, but its inner edge must have a large capacity. With capacity
one the cut could "barricade" the vault itself.

</details>

**2.** A path found early sends flow the long way round. Why does this not spoil
the answer?

<details>
<summary>Solution</summary>

Every edge has a reverse edge that gains capacity as flow is sent. A later path
may use it, which cancels the earlier choice.

</details>

## References

1. L. R. Ford and D. R. Fulkerson, "Maximal flow through a network", *Canadian
   Journal of Mathematics*, vol. 8, pp. 399–404, 1956.
   [doi:10.4153/CJM-1956-045-5](https://doi.org/10.4153/CJM-1956-045-5)
2. E. A. Dinic, "Algorithm for solution of a problem of maximum flow in a
   network with power estimation", *Soviet Mathematics Doklady*, vol. 11,
   pp. 1277–1280, 1970.
