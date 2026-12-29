# Gas Leak: constraints and counting

Somewhere in the workings are pockets of gas. Each cell you reach reads how many
of the eight cells round it hold one. Get to the green cell without stepping into
gas.

<iframe src="play/arcade/index.html?game=gasleak&size=16" title="Gas Leak" width="100%" height="860" loading="lazy"></iframe>

**O** marks the cells proven safe with a dot and those proven bad with a ring,
and writes the percentage risk on the others that the readings say something
about.

## What a reading says

Each reading is a statement about some unknown cells: exactly so many of them
hold gas.

```cpp
{{#include ../src/gasleak.hpp:constraint}}
```

Deciding whether a board of such statements can be satisfied at all is
NP-complete [1], so no method is known that is quick on every board. Most boards
met in play are easy.

## Propagation

First the cheap reasoning. A statement needing no gas clears its cells. One
needing gas in all of them condemns them. Each settled cell shortens other
statements, which may then settle more.

```cpp
{{#include ../src/gasleak.hpp:propagate}}
```

## Counting

What is left is counted. Statements that share no cells cannot affect each
other, so each linked group is taken alone and every way of filling it is tried,
dropping a branch as soon as a statement breaks. Since each cell holds gas
independently with chance *p*, an arrangement with *k* pockets has a weight
proportional to (*p* / (1 − *p*))^*k*. The risk of a cell is the weight of the
arrangements with gas there, over the weight of them all.

```cpp
{{#include ../src/gasleak.hpp:count}}
```

A cell is called proven only when no solution, or every solution, has gas in it.
That is a matter of counting solutions, not of rounding a small number to zero.
The tests compare all of this with every arrangement of 16 cells.

## Can it be won?

A player that always takes the least risky cell it can reach won all 20 games of
side 16. One that walks straight for the exit lost all 20.

## Limitations

- A group that needs more than 200,000 search nodes is given up, and its cells
  are shown at the base rate.
- Maps with no safe way out are redrawn, and the cells near the start are kept
  clear. The solver is not told either fact, so its percentages are those of the
  plain model.
- A risk says nothing of what a step would teach you. The best move is not
  always the safest one.

## Exercises

**1.** A reading of 0 is the most useful one. Why?

<details>
<summary>Solution</summary>

It clears every neighbour at once, with no search.

</details>

**2.** Why may groups be counted one at a time here, when a fixed total number of
pockets would forbid it?

<details>
<summary>Solution</summary>

With independent cells, the weight of an arrangement is a product, one factor
for each cell. A fixed total would tie the groups together: more gas in one
would mean less elsewhere.

</details>

## References

1. R. Kaye, "Minesweeper is NP-complete", *The Mathematical Intelligencer*,
   vol. 22, no. 2, pp. 9–15, 2000.
   [doi:10.1007/BF03025367](https://doi.org/10.1007/BF03025367)
