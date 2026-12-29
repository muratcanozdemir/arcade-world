# Dead Calm: particle filters

A submarine is somewhere near, running silent. Each turn it may drift one cell,
and each turn your sonar gives one number: roughly how far away it is. You have
six depth charges.

<iframe src="play/arcade/index.html?game=deadcalm&size=24" title="Dead Calm" width="100%" height="860" loading="lazy"></iframe>

Arrows move your ship. **Space** drops a charge, which reaches your own cell and
the eight round it. **O** shows where the submarine may be, and **F** changes the
filter.

## Keeping a belief

One range says only that the submarine is near some circle. The answer is not to
pick a spot but to keep a probability for every spot, and to change it in two
steps each turn: **predict** how the submarine may have moved, then **weigh**
each place by how well it explains the new range.

Both filters rest on the same model of how the submarine moves and how wrong a
range can be. The errors are normal, and drawn by the method of Box and Muller
[1].

```cpp
{{#include ../src/deadcalm.hpp:model}}
```

## Exactly

On a grid there are finitely many places, so the probabilities can simply be
stored, one per cell. This is the Bayes filter with nothing left out.

```cpp
{{#include ../src/deadcalm.hpp:exact}}
```

## By guessing

A particle filter keeps a crowd of guesses in place of the table [2]. Each guess
moves as the submarine would. After a range comes in, the guesses are redrawn in
proportion to how well they explain it, so the crowd gathers where the
submarine can be.

```cpp
{{#include ../src/deadcalm.hpp:particle}}
```

## The game

```cpp
{{#include ../src/deadcalm.hpp:deadcalm}}
```

## What it costs

Milliseconds per turn, and how far the particle belief is from the exact one:
half the sum of the differences over all cells, 0 meaning the same and 1 meaning
nothing in common. Means of 20 turns.

| Side | Particles | Exact: ms | Particle: ms | Distance |
|---|---|---|---|---|
| 16 | 300 | 0.005 | 0.01 | 0.27 |
| 16 | 3,000 | 0.005 | 0.08 | 0.08 |
| 64 | 3,000 | 0.08 | 0.07 | 0.18 |
| 64 | 30,000 | 0.08 | 0.73 | 0.06 |
| 256 | 3,000 | 1.37 | 0.07 | 0.56 |
| 256 | 30,000 | 1.41 | 0.71 | 0.20 |

On a grid this small the exact filter is hard to beat, and it is the better one
to use. The particle filter's cost does not grow with the world, but its error
does unless it is given more particles. It earns its place where no table can be
made: where the position is a real number, or has many parts, such as a heading
and a speed.

The game uses one particle per cell, but never fewer than 3,000 nor more than
30,000.

## Can it be won?

A simple player that sails towards the likeliest cell, and fires once the chance
of a hit reaches 30%, won 17 of 20 games of side 24. One that fires without
waiting lost all 20.

## Limitations

- The filters know the submarine's habits exactly. A real hunter would not.
- The submarine takes no notice of you.
- Ranges carry no bearing, and there is only one ship, so a single turn leaves a
  whole ring of possibilities.

## Exercises

**1.** Why does a ship that keeps still learn so little?

<details>
<summary>Solution</summary>

Every range is measured from the same point, so they all describe the same ring.
Moving gives rings with other centres, and where they cross is where to look.

</details>

**2.** What goes wrong if the particles are weighed but never redrawn?

<details>
<summary>Solution</summary>

The weights multiply turn after turn until almost all the weight sits on a few
guesses. The rest still cost time and tell nothing.

</details>

## References

1. G. E. P. Box and M. E. Muller, "A note on the generation of random normal
   deviates", *The Annals of Mathematical Statistics*, vol. 29, no. 2,
   pp. 610–611, 1958. [doi:10.1214/aoms/1177706645](https://doi.org/10.1214/aoms/1177706645)
2. N. J. Gordon, D. J. Salmond and A. F. M. Smith, "Novel approach to
   nonlinear/non-Gaussian Bayesian state estimation", *IEE Proceedings F*,
   vol. 140, no. 2, pp. 107–113, 1993.
   [doi:10.1049/ip-f-2.1993.0015](https://doi.org/10.1049/ip-f-2.1993.0015)
