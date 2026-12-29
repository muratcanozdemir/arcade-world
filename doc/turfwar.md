# Turf War: Monte Carlo tree search

You and the red robot take turns. Each cell you enter is fenced off for good.
Whoever cannot move on their turn loses. One arrow is one move, so there is no
hurry.

<iframe src="play/arcade/index.html?game=turfwar&size=24" title="Turf War" width="100%" height="860" loading="lazy"></iframe>

**O** shows how often the search tried each move for the red robot’s last reply,
on the cells those moves led to.

## Search without knowing what is good

The game tree is far too large to search to the end. Monte Carlo tree search
grows only the part that looks promising, judging a position by playing it out at
random [1, 2]. Each round has four steps:

1. **Select**: walk down the tree, at each node taking the child with the best
   upper bound.
2. **Expand**: add one new child.
3. **Simulate**: play random moves from there.
4. **Back up**: credit the result to every node on the way up.

The bound is the child's win rate plus a bonus that is large for children rarely
tried. That is UCT [2].

```cpp
{{#include ../src/mcts.hpp:uct}}
```

Moves are made on the real board and then undone, so a round never copies the
world. The position is small to describe:

```cpp
{{#include ../src/mcts.hpp:state}}
```

## Cutting the playouts short

On a large board a random game runs for hundreds of moves and says little. After
24 moves the playout stops and counts territory instead: which free cells each
robot can reach first.

```cpp
{{#include ../src/mcts.hpp:voronoi}}
```

## How strong is it?

With 1,500 rounds a reply took 6.1 ms on average on a side of 24. It won all 20
games against a player that moves at random, after 40 ticks on average.

That is a low bar. It has not been measured against a person, or against other
programs.

## Limitations

- The tree is thrown away after every move.
- The territory count stops after 600 cells, so on a large world it sees only
  the neighbourhood.
- The playouts move at random, and often walk into pockets that no player would.

## Exercises

**1.** Why does the code flip the result at each level while backing up?

<details>
<summary>Solution</summary>

The players alternate. A win for the one who moved into a node is a loss for the
one who moved into its parent.

</details>

**2.** What happens if the bonus term is removed?

<details>
<summary>Solution</summary>

The search commits to whichever move did well first. A good move that lost its
first playout might never be tried again.

</details>

## References

1. R. Coulom, "Efficient selectivity and backup operators in Monte-Carlo tree
   search", *Computers and Games*, LNCS 4630, pp. 72–83, Springer, 2007.
   [doi:10.1007/978-3-540-75538-8_7](https://doi.org/10.1007/978-3-540-75538-8_7)
2. L. Kocsis and C. Szepesvári, "Bandit based Monte-Carlo planning", *Machine
   Learning: ECML 2006*, LNCS 4212, pp. 282–293, Springer, 2006.
   [doi:10.1007/11871842_29](https://doi.org/10.1007/11871842_29)
