# Black Ice: value iteration and Q-learning

Cross the frozen yard to the green flag. A step goes where you mean it to 8 times
in 10. Once in 10 it goes to one side, and once in 10 to the other. Blue is open
water.

<iframe src="play/arcade/index.html?game=blackice&size=16" title="Black Ice" width="100%" height="860" loading="lazy"></iframe>

**O** shades each cell by its worth and draws the preferred move. **F** switches
between the computed answer and the learned one. With the overlay on, the
learner practises while the game is open.

## The problem

```cpp
{{#include ../src/blackice.hpp:yard}}
```

Where you will be is partly chance, so a route is no use. What is needed is a
**policy**: a move for every cell you might end up in. A wall behind a slip is
safety: walking with your back to the water, so to speak, is often worth a
detour.

## Knowing the rules

Bellman's equation says what a cell is worth: the best, over moves, of the mean
worth of where the move may end [1]. Value iteration applies it until the
numbers stop changing.

```cpp
{{#include ../src/blackice.hpp:values}}
```

## Not knowing them

Q-learning is not told how slippery the ice is, or even where the water lies. It
keeps a guess for every cell and move, and corrects it from each step it takes
[2].

```cpp
{{#include ../src/blackice.hpp:q}}
```

## What it costs

Value iteration, to a change below one ten-millionth:

| Side | Sweeps | ms |
|---|---|---|
| 16 | 110 | 0.4 |
| 64 | 129 | 7 |
| 256 | 195 | 212 |

Q-learning on one yard of side 16, as the share of cells where its move is as
good as the best:

| Walks | Share |
|---|---|
| 1,000 | 55% |
| 10,000 | 71% |
| 100,000 | 91% |

## Can it be won?

Following the computed policy won all 20 games of side 16. Heading straight for
the flag won 3.

## Limitations

- The policy knows nothing of the move limit. The discount merely makes it prefer
  shorter ways.
- The learner starts its walks all over the yard, which a creature living there
  could not.
- The learning rate and the rate of random moves are fixed, so the last few
  cells may never settle.

## Exercises

**1.** What would a discount of 1 change?

<details>
<summary>Solution</summary>

A cell's worth would be the chance of ever arriving. Where some way is wholly
safe, many moves would tie at 1, including ones that go nowhere.

</details>

**2.** Why does the learner sometimes move at random?

<details>
<summary>Solution</summary>

A move never tried keeps its first guess. Without chance moves the learner can
settle on the first way that worked.

</details>

## References

1. R. Bellman, *Dynamic Programming*, Princeton University Press, 1957.
2. C. J. C. H. Watkins and P. Dayan, "Q-learning", *Machine Learning*, vol. 8,
   pp. 279–292, 1992.
   [doi:10.1007/BF00992698](https://doi.org/10.1007/BF00992698)
