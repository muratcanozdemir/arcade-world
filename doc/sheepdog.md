# Sheepdog: flocking and spatial hashing

You are the dog. Sheep keep clear of you and like each other's company. Drive
them into the tan pen in the north-east corner.

<iframe src="play/arcade/index.html?game=sheepdog&size=32" title="Sheepdog" width="100%" height="860" loading="lazy"></iframe>

**O** shows the buckets that hold sheep, and how far the dog is felt. **F**
switches between the spatial hash and checking every pair.

## Three rules

Reynolds showed that a flock needs no leader [1]. Each member looks at those near
it and does three things:

- **cohesion**: move towards their middle;
- **alignment**: turn towards their average velocity;
- **separation**: move away from any that is too close.

Here a fourth rule, fear of the dog, does the herding. The sheep live at real
positions, not in cells.

```cpp
{{#include ../src/boids.hpp:flock}}
```

All sheep read the old positions and write new ones, so the order in which they
are visited makes no difference.

## Finding the neighbours

Comparing every sheep with every other takes *n*² looks. Instead, cut the field
into squares as wide as a sheep can see, and put each sheep in its square's list.
Everything a sheep can see is then in nine squares.

```cpp
{{#include ../src/boids.hpp:hash}}
```

The lists are two arrays: `head` holds the first sheep of each square and `next`
the one after each sheep. Rebuilding them every tick allocates nothing once they
have grown.

## What it costs

Pairs looked at, and milliseconds per step, with the field grown to keep the
sheep equally spread:

| Sheep | Hash: pairs | Hash: ms | Every pair: pairs | Every pair: ms |
|---|---|---|---|---|
| 50 | 246 | 0.002 | 2,500 | 0.003 |
| 200 | 988 | 0.008 | 40,000 | 0.041 |
| 600 | 3,178 | 0.034 | 360,000 | 0.290 |
| 3,000 | 15,188 | 0.198 | 9,000,000 | 6.222 |

With 50 sheep the hash hardly matters. With 3,000 it is thirty times faster.

## Limitations

- Sheep crowded into one square bring back the *n*² cost among themselves. A dog
  that does its job well makes this happen.
- The sheep have no idea where the pen is, and walls are left out of this world.
- A sheep that reaches the pen is counted and taken off the field.

## Exercises

**1.** Why nine squares and not one?

<details>
<summary>Solution</summary>

A sheep near the edge of its square can see into the next. Because a square is as
wide as the sight radius, it can never see past the next.

</details>

**2.** What would squares three times as wide cost?

<details>
<summary>Solution</summary>

Still correct, but each look would cover nine times the area, and so about nine
times the pairs.

</details>

## References

1. C. W. Reynolds, "Flocks, herds and schools: a distributed behavioral model",
   *Computer Graphics* (SIGGRAPH '87), vol. 21, no. 4, pp. 25–34, 1987.
   [doi:10.1145/37401.37406](https://doi.org/10.1145/37401.37406)
