# Night Watch: retrograde analysis

Catch the thief. You move a cell or wait, then the thief does the same, except
that every third turn the thief stops for breath. The thief makes no mistakes.

<iframe src="play/arcade/index.html?game=nightwatch&size=16" title="Night Watch" width="100%" height="860" loading="lazy"></iframe>

Arrows move, **Space** waits. **O** shows, on the cells you can step to, how many
turns the capture would then take, and shades the whole world by how good each
cell is.

## Why the thief rests

On an open grid a guard no faster than the thief never wins: the thief can keep
circling a block of four cells. Which graphs let a single pursuer win is a
classic question [1], and grids with loops are not among them. The rest gives
you the edge.

## Solving the game

A position is the two cells, the point reached in the cycle of three, and whose
turn it is. There are few enough to store a value for every one.

```cpp
{{#include ../src/nightwatch.hpp:position}}
```

Searching forwards from the start would go round in circles, since positions
repeat. So start at the end. A position with the thief within reach is won in
one. A position where **every** thief move leads to a won position is lost for
the thief. A position with **some** guard move to such a one is won in one turn
more. Carry on until nothing new is found. What is left unmarked, the thief can
hold for ever. This is how chess endgames are solved [2].

```cpp
{{#include ../src/nightwatch.hpp:retrograde}}
```

Both sides then play by looking values up: you by taking the smallest, the thief
by taking the largest.

## What it costs

| Side | Positions | ms to solve | Longest capture |
|---|---|---|---|
| 8 | 24,576 | 0.4 | 16 |
| 16 | 393,216 | 4.6 | 31 |
| 24 | 1,990,656 | 24 | 46 |
| 32 | 6,291,456 | 82 | 64 |

The positions grow as the fourth power of the side. At 256 there would be about
26 thousand million of them, so this game stops at 32.

## Can it be won?

The time allowed is the perfect capture plus an eighth, plus one. A player that
always steps towards the thief won 3 of 20 games of side 16.

## Limitations

- The thief maximises the turns until capture, and breaks ties by distance. It
  does not try to lead an imperfect guard astray.
- A map on which the guard could not win is thrown away.
- A table gives the best move and no reason for it.

## Exercises

**1.** Why does a thief position keep a count of its moves?

<details>
<summary>Solution</summary>

It is lost only when all of them are refuted. The count falls as each is, so no
position has to be examined again and again.

</details>

**2.** What does a position still unmarked at the end mean?

<details>
<summary>Solution</summary>

The thief has a reply to everything, for ever. No line of play forces a capture.

</details>

## References

1. R. Nowakowski and P. Winkler, "Vertex-to-vertex pursuit in a graph",
   *Discrete Mathematics*, vol. 43, pp. 235–239, 1983.
   [doi:10.1016/0012-365X(83)90160-7](https://doi.org/10.1016/0012-365X(83)90160-7)
2. K. Thompson, "Retrograde analysis of certain endgames", *ICCA Journal*,
   vol. 9, no. 3, pp. 131–139, 1986.
