# Introduction

Arcade World grew out of Robot World, which began in 2011 as the setting of an exercise in a first programming
course: robots on a grid of 16 by 16 cells, with walls and things to pick up.
This book takes the grid, makes it as large as 256 by 256, and puts five small
games on it. Each game is built around one algorithm, plays in the page, and
can draw that algorithm at work.

| Game | You | The algorithm |
|---|---|---|
| [Traffic Jam](traffic.md) | trick the cars that chase you into crashing | A* and a breadth-first flow field |
| [Bonk](bonk.md) | find a flag in a maze you cannot see | Wilson's uniform mazes |
| [Sheepdog](sheepdog.md) | herd sheep into a pen | flocking, with a spatial hash |
| [Paperwork](paperwork.md) | race a rival to every desk | nearest neighbour and 2-opt |
| [Turf War](turfwar.md) | fence a robot in before it fences you in | Monte Carlo tree search |

The games are written in C++17 and compiled to WebAssembly. Their rules and
algorithms know nothing of the browser, so they are tested and measured as an
ordinary native program. The code in these pages is included from the source
files when the book is built.

The exercise that started it, a game of Snake, is [still here](snake.md).
