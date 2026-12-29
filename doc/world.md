# The world

Every game stands on the same grid. A cell has four sides, any of which can be a
wall, and a wall belongs to both cells that it separates.

```cpp
{{#include ../src/grid.hpp:grid}}
```

The walls are one byte per cell, so the largest world, 256 by 256, takes 64 KiB.
Looking a wall up is one array read, whatever the size.

## Chance that repeats

Walls, mazes, sheep and playouts all come from one small generator, a 32-bit
xorshift [1]. The same seed gives the same game. Add `?game=bonk&seed=5` to the
address of the [player](play/arcade/index.html) to play one maze again.

```cpp
{{#include ../src/grid.hpp:rng}}
```

## Ticks and frames

A game changes by `tick(key)`, or by `act()` when the space bar is pressed (and `rotate()` for **T**), and
describes itself by `frame()`. The page calls `tick` a few times a second.
Everything moves in one of those two and is drawn once afterwards.

The 2011 engine did it differently: each robot's move slept for a moment and then
redrew the whole world. That suits one snake. With sixty cars, one round would
have taken seconds.

## A world larger than the window

The page shows at most 28 by 22 cells, fewer on a phone, with a camera that follows you, and a map
of the whole world underneath at one pixel per cell. Only the visible cells are
drawn.

## Limitations

The frame copies the walls and floor of the whole world on every tick, visible
or not. At 65,536 cells that is cheap next to the algorithms, but it is waste.

## Exercises

**1.** How many walls can there be inside a 16 by 16 world, not counting its
border?

<details>
<summary>Solution</summary>

There are 16 rows with 15 walls between neighbours in each, and the same for the
columns: 16 × 15 × 2 = 480.

</details>

**2.** Why does `setWall` write two cells?

<details>
<summary>Solution</summary>

So that `blocked` can answer from one byte. With only one side stored, asking
about the west or south side would mean finding the neighbour first, and testing
for the border.

</details>

## References

1. G. Marsaglia, "Xorshift RNGs", *Journal of Statistical Software*, vol. 8,
   no. 14, 2003. [doi:10.18637/jss.v008.i14](https://doi.org/10.18637/jss.v008.i14)
