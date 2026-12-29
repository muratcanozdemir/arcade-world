# Paperwork: routes and 2-opt

You and a blue rival each have to visit every desk. The rival has a plan, and
keeps improving it. It also rests one tick in twelve.

<iframe src="play/arcade/index.html?game=paperwork&size=32" title="Paperwork" width="100%" height="860" loading="lazy"></iframe>

**O** shows the rival's route. Watch it lose its crossings.

## The problem

Finding the shortest route through many points is the travelling salesman
problem, which is NP-hard. Good routes are still easy to find.

## A first route: nearest neighbour

Always go to the closest desk not yet visited [1].

```cpp
{{#include ../src/tour.hpp:nearest}}
```

It starts well and ends badly: the desks it skipped are left far apart.

## Improving it: 2-opt

Take a stretch of the route and reverse it. Only the two links at its ends
change, so the gain is known from four distances. Keep the change if the route
gets shorter [2].

```cpp
{{#include ../src/tour.hpp:twoopt}}
```

The rival makes one such change per tick, to what is left of its route, so you
can watch the route improve as it goes.

## What it is worth

Mean route length over 100 worlds of side 64:

| Desks | In the order listed | Nearest neighbour | Then 2-opt |
|---|---|---|---|
| 10 | 443 | 218 | 205 |
| 20 | 864 | 309 | 289 |
| 40 | 1,735 | 457 | 413 |

A player who goes to the nearest desk each time, with no 2-opt, won 9 of 20
games on a side of 32.

## Limitations

- The world has no walls, so the distance between desks is the Manhattan
  distance. With walls it would take a search for each pair.
- 2-opt stops at a route that no single reversal improves. That need not be the
  shortest.

## Exercises

**1.** A route on a flat map crosses itself. Why can 2-opt always shorten it,
with straight-line distances?

<details>
<summary>Solution</summary>

Reversing the stretch between the crossing links uncrosses them, and by the
triangle inequality the two new links are shorter than the two that crossed.

</details>

**2.** Does the same hold for the Manhattan distance used here?

<details>
<summary>Solution</summary>

Not always strictly. The new links are never longer, but they can be exactly as
long, and then the code, which asks for a gain, leaves the crossing in place.

</details>

## References

1. D. J. Rosenkrantz, R. E. Stearns and P. M. Lewis II, "An analysis of several
   heuristics for the traveling salesman problem", *SIAM Journal on Computing*,
   vol. 6, no. 3, pp. 563–581, 1977.
   [doi:10.1137/0206041](https://doi.org/10.1137/0206041)
2. G. A. Croes, "A method for solving traveling-salesman problems", *Operations
   Research*, vol. 6, no. 6, pp. 791–812, 1958.
   [doi:10.1287/opre.6.6.791](https://doi.org/10.1287/opre.6.6.791)
