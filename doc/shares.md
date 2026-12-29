# Unequal Shares: Sprague-Grundy theory

Take turns walling a pen into two unequal pens. A wall goes straight across one
pen. Whoever has nowhere left to build loses.

<iframe src="play/arcade/index.html?game=shares&size=16" title="Unequal Shares" width="100%" height="860" loading="lazy"></iframe>

Arrows move, **T** turns the wall, **Space** builds it along the blue line.
**O** writes each pen's number on it. **F** swaps the perfect rival for one that
builds anywhere.

## A game that falls apart

A wall in one pen changes nothing in the others. So the yard is a sum of small
games, and the theory of such sums says that each can be replaced by a single
number: the smallest that none of its moves leads to (its *minimum excluded*
value, or mex). The value of several pens together is the exclusive or of their
numbers, and the player to move loses exactly when it is 0 [1, 2].

```cpp
{{#include ../src/shares.hpp:grundy}}
```

So the rival does not search the game. It looks for one wall that brings the
exclusive or to 0.

```cpp
{{#include ../src/shares.hpp:reply}}
```

The yard you are given never sums to 0: there is always a way to win, and the
numbers tell you where it is.

## What it costs

| Largest side | Time for the table | Largest number | Pens worth 0 |
|---|---|---|---|
| 8 | 0.008 ms | 2 | 16 of 64 |
| 32 | 0.049 ms | 4 | 64 of 1024 |
| 128 | 3.4 ms | 7 | 100 of 16384 |

Against the perfect rival, a player who built anywhere won 0 of 200 yards.

The tests play out every possible game on small yards and compare: the first
player can win exactly when the exclusive or is not 0.

## Limitations

- When no wall brings the sum to 0, the rival is lost and builds at random. It
  does not try to make things hard for you.
- The yard is at most 32 cells a side, to keep a game short.

## Exercises

**1.** Why is a wall that leaves two equal halves not allowed?

<details>
<summary>Solution</summary>

Two equal pens have equal numbers, which cancel. The first player could also
copy every move in one half into the other. Barring equal halves removes that.

</details>

**2.** How much is a 2 by 2 pen worth?

<details>
<summary>Solution</summary>

Nothing: every wall across it leaves two equal halves, so it has no move, and
the smallest number that no move leads to is 0.

</details>

## References

1. R. P. Sprague, "Über mathematische Kampfspiele", *Tôhoku Mathematical
   Journal*, vol. 41, pp. 438–444, 1935–36.
2. P. M. Grundy, "Mathematics and games", *Eureka*, vol. 2, pp. 6–8, 1939.
