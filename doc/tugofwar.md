# Tug of War: alpha-beta search

Two robots push the same blocks. You score a block by getting it into the top
row, the red robot by getting one into the bottom row, and it does not matter
who gave the last push. When the turns run out the score decides, and if it is
level, whose blocks have gained more ground.

<iframe src="play/arcade/index.html?game=tugofwar&size=8" title="Tug of War" width="100%" height="860" loading="lazy"></iframe>

Each arrow is one move. **O** shows what each of your moves is worth, looking
nine moves ahead, which is three times as far as the rival looks. **F** turns
the table of positions off and on.

## Looking ahead

A move is as good as the worst the other side can then do to you, and their
moves are judged the same way, down to some depth. There the position is scored
by rule of thumb.

```cpp
{{#include ../src/tugofwar.hpp:evaluate}}
```

Trying every line is *minimax*. **Alpha-beta** gets the same answer with less
work: once a reply shows that a move is worse than one already found, the other
replies to it need not be looked at [1].

## Remembering positions

Different orders of moves often lead to the same position. Each position gets a
number made by XOR-ing one random number for each thing on the board [2]. A move
changes only a few things, so the number is updated, not worked out again.

```cpp
{{#include ../src/tugofwar.hpp:arena}}
```

The result of a search is kept under that number. The table also remembers the
best move, which is tried first next time, and alpha-beta cuts most when the
best move comes first. So the search goes one deeper at a time.

```cpp
{{#include ../src/tugofwar.hpp:negamax}}
```

## What it costs

Means over 30 positions of one game on a board of side 8:

| Depth | Minimax | Alpha-beta | With the table |
|---|---|---|---|
| 5 | 888 | 251 | 209 |
| 7 | 12,515 | 1,744 | 752 |
| 9 | 173,178 | 14,821 | 3,212 |
| 11 | 2,364,563 | 95,875 | 8,587 |

At depth 11 that is 220 ms, 8 ms and 0.7 ms. At depth 5 the table costs more
time than it saves, since it has to be cleared first.

## Can it be won?

A player that searches as above, with one move in ten at random so that games
differ, against a rival looking 3 ahead won 2 to 6 of 20 games of side 8, and 7
to 9 of side 16. Against a rival looking 7 ahead it won at most 1 of 20, so the
rival in the page looks 3 ahead.

## Limitations

- The search knows nothing of the turn limit.
- A stored result is used only for a search of the same depth. Programs that
  play to win also take deeper results, and then their answers are no longer
  exactly those of minimax.
- Two positions could get the same 64-bit number. It is very unlikely.
- Alpha-beta assumes that the other side answers as well as it can.

## Exercises

**1.** Why does a shorter win score more than a longer one?

<details>
<summary>Solution</summary>

The depth that is left is added to the score of a win. Without it, a program
that can win now might as happily win later, and go on putting it off.

</details>

**2.** Why must a stored value be marked as exact, a lower bound or an upper
bound?

<details>
<summary>Solution</summary>

A search that was cut off knows only that the value is at least, or at most,
what it found. Reading a bound as exact would give wrong answers.

</details>

## References

1. D. E. Knuth and R. W. Moore, "An analysis of alpha-beta pruning",
   *Artificial Intelligence*, vol. 6, no. 4, pp. 293–326, 1975.
   [doi:10.1016/0004-3702(75)90019-3](https://doi.org/10.1016/0004-3702%2875%2990019-3)
2. A. L. Zobrist, "A new hashing method with application for game playing",
   Technical Report 88, University of Wisconsin, 1970.
