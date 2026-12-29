# Infestation: a genetic algorithm

Pests come from the far side for your larder, in eight waves. You set traps.
Each wave is bred from those of the last that got furthest.

<iframe src="play/arcade/index.html?game=infestation&size=16" title="Infestation" width="100%" height="860" loading="lazy"></iframe>

Arrows move, **Space** sets a trap, which takes two pests. **O** shows where
pests died in the last wave and the average genes. **F** stops selection, so
that each wave is drawn at random.

## Genes

A pest has five numbers, saying how much it likes or dislikes each thing it can
sense about a cell next to it.

```cpp
{{#include ../src/infestation.hpp:genes}}
```

It does not take the best-scoring cell every time. It draws one, with better
scores more likely.

```cpp
{{#include ../src/infestation.hpp:choose}}
```

Nothing tells a pest that traps are bad, or that the larder is good. A new game
starts with genes drawn at random.

## Selection

```cpp
{{#include ../src/infestation.hpp:fitness}}
```

```cpp
{{#include ../src/infestation.hpp:breed}}
```

Choosing parents as the best of three favours the fit without shutting out the
rest. Crossover and mutation keep new combinations coming [1].

## Does it matter?

A scripted player sets traps on every other cell before the larder, on 20 maps
of side 16:

| Waves | Larder held | Mean wave reached |
|---|---|---|
| bred | 7 of 20 | 6.4 |
| random | 20 of 20 | 8.0 |

The same traps that stop random pests for ever fail against bred ones. With no
traps at all the larder was lost 20 times of 20.

## Limitations

- Five genes allow only simple habits. A pest cannot plan a way round.
- The waves are small, so chance plays a part in what survives.
- Traps left from earlier waves stay where they are.

## Exercises

**1.** Why keep the two best unchanged?

<details>
<summary>Solution</summary>

Otherwise the best genes found could be lost to an unlucky crossover or
mutation, and a wave could be worse than the last for no other reason.

</details>

**2.** A pest that dies close to the larder scores well. Why is that right?

<details>
<summary>Solution</summary>

It gives selection something to work with before any pest has arrived. If only
arrival counted, every early pest would score the same.

</details>

## References

1. J. H. Holland, *Adaptation in Natural and Artificial Systems*, University of
   Michigan Press, 1975.
