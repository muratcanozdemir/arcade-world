# Introduction

Arcade World grew out of Robot World, which began in 2011 as the setting of an exercise in a first programming
course: robots on a grid of 16 by 16 cells, with walls and things to pick up.
This book takes the grid, makes it as large as 256 by 256, and puts nineteen small
games on it, to show the range of algorithms that games can be built from. Each
game is built around one technique, plays in the page, and can show it at work.

| Family | Game | You | Algorithm |
|---|---|---|---|
| search and planning | [Traffic Jam](traffic.md) | trick the cars that chase you into crashing | A* and a breadth-first flow field |
| | [Loading Bay](loadingbay.md) | route robots that must not collide | conflict-based search |
| | [Cargo](cargo.md) | fit odd-shaped crates into a truck | exact cover with dancing links |
| | [Paper Round](round.md) | beat a planned delivery round | simulated annealing |
| opponents | [Turf War](turfwar.md) | fence a robot in before it fences you in | Monte Carlo tree search |
| | [Night Watch](nightwatch.md) | catch a thief who plays perfectly | retrograde analysis |
| | [Tug of War](tugofwar.md) | push blocks against a robot that looks ahead | alpha-beta search and a transposition table |
| | [Smugglers](smugglers.md) | bluff your way past a guard | counterfactual regret minimisation |
| | [Unequal Shares](shares.md) | wall a yard so that your rival cannot | Sprague-Grundy values |
| not knowing | [Dead Calm](deadcalm.md) | hunt a submarine by noisy sonar | particle and Bayes filters |
| | [Gas Leak](gasleak.md) | walk past gas you cannot see | constraint propagation and model counting |
| chance and learning | [Black Ice](blackice.md) | cross ice that makes you slip | value iteration and Q-learning |
| | [Infestation](infestation.md) | trap pests that breed to get past you | genetic algorithm |
| graphs | [Lockdown](lockdown.md) | seal a vault with few barricades | maximum flow and minimum cut |
| | [Bonk](bonk.md) | find a flag in a maze you cannot see | Wilson's uniform mazes |
| geometry and physics | [Searchlights](searchlights.md) | cross a yard unseen | visibility polygons and set cover |
| | [Tow Line](towline.md) | drag a load on a rope | Verlet integration and constraints |
| | [Counterweight](counterweight.md) | build towers on a seesaw | rigid bodies and sequential impulses |
| many movers | [Sheepdog](sheepdog.md) | herd sheep into a pen | flocking with a spatial hash |

On a phone or tablet, arrow buttons appear under the board. The middle one
does what the text calls **Space**, and a **Turn** button stands for **T**.

The games are written in C++17 and compiled to WebAssembly. Their rules and
algorithms know nothing of the browser, so they are tested and measured as an
ordinary native program. The code in these pages is included from the source
files when the book is built.

The exercise that started it, a game of Snake, is [still here](snake.md).
