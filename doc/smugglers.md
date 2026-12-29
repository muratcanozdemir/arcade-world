# Smugglers: counterfactual regret

Each night you are handed contraband or straw, and only you know which. You walk
to a gate. The guard sees the gate, not the load, and searches you or waves you
through. Make 40 in 20 nights.

<iframe src="play/arcade/index.html?game=smugglers&size=16" title="Smugglers" width="100%" height="860" loading="lazy"></iframe>

The number on a gate is what contraband pays there. **O** shows under each gate
how likely a search is, in percent, and what a guard who knew your habits would
leave you. **F** swaps the guard for one who studies you.

```cpp
{{#include ../src/smugglers.hpp:border}}
```

## Why you must bluff

If you carried contraband to one gate and straw to another, the guard would
soon search the one and wave at the other. Some nights straw has to go where the
contraband goes. The guard, for the same reason, can neither always search nor
never search. In an **equilibrium** neither side gains by changing alone.

## Regret

Play again and again. After each round, note how much better each choice would
have done than what you did, and add it up. Then choose each in proportion to
its total, where that is positive. In a two-sided game where one gains what the
other loses, the *average* of what the two play tends to an equilibrium. When
some players cannot see what others know, the regrets are weighted by how likely
it was to reach that point. That is counterfactual regret minimisation [1, 2].

```cpp
{{#include ../src/smugglers.hpp:cfr}}
```

## How near is near enough?

Against the guard's average, work out the most a smuggler could get. Against the
smuggler's average, the least a guard could hold them to. At an equilibrium the
two are equal.

```cpp
{{#include ../src/smugglers.hpp:exploit}}
```

| Rounds | Best smuggler | Best guard | Gap |
|---|---|---|---|
| 10 | 2.39 | 0.82 | 1.57 |
| 100 | 2.09 | 1.86 | 0.23 |
| 1,000 | 2.02 | 1.95 | 0.07 |
| 10,000 | 2.01 | 1.99 | 0.02 |

With three gates the game trains for 3,000 rounds, and comes to this:

| Gate | Straw goes there | Contraband goes there | Searched |
|---|---|---|---|
| 1 | 25% | 50% | 26% |
| 2 | 25% | 25% | 41% |
| 3 | 49% | 25% | 51% |

## The guard who studies you

```cpp
{{#include ../src/smugglers.hpp:reading}}
```

Over 2,000 games:

| You | Equilibrium guard | Studying guard |
|---|---|---|
| mix as above | won 50%, mean 39.8 | won 53%, mean 40.2 |
| richest gate with contraband, cheapest with straw | won 49%, mean 38.9 | won 0%, mean −14.1 |

The equilibrium guard cannot be beaten on average, and does not punish mistakes
of this kind. The studying guard does, and could itself be fooled.

## Limitations

- The payoffs are chosen so that every gate is worth using.
- The guard has one equilibrium here. The smuggler has many, and the page's is
  only the one that training arrives at.
- A game is short, so luck counts for much.

## Exercises

**1.** A search of straw at gate *i* pays you *cᵢ*. Why must the guard search
that gate with chance 2 / *cᵢ*, if straw is to be worth 2 everywhere?

<details>
<summary>Solution</summary>

Straw waved through pays nothing, so it is worth the chance of a search times
*cᵢ*. Setting that to 2 gives the answer: 25%, 40% and 50%.

</details>

**2.** Why the average of the strategies, not the last one?

<details>
<summary>Solution</summary>

The current strategies chase each other round: more searching makes less
contraband, which makes less searching. The average settles.

</details>

## References

1. M. Zinkevich, M. Johanson, M. Bowling and C. Piccione, "Regret minimization
   in games with incomplete information", *Advances in Neural Information
   Processing Systems*, vol. 20, 2007.
   [Paper](https://proceedings.neurips.cc/paper/2007/hash/08d98638c6fcd194a4b1e6992063e944-Abstract.html)
2. O. Tammelin, "Solving large imperfect information games using CFR+", 2014.
   [arXiv:1407.5042](https://arxiv.org/abs/1407.5042)
