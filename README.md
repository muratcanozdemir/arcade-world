# Arcade World

A tour of game algorithms: nineteen small games on a walled grid of up to 256 by 256
cells, each built around a different technique, written in C++ and played in the
browser, with a keyboard or a touch screen. Each game can show its algorithm at
work.

**[Read the book and play](https://muratcanozdemir.github.io/arcade-world/)**

| Family | Game | You | Algorithm |
|---|---|---|---|
| search and planning | Traffic Jam | trick the cars that chase you into crashing | A* and a breadth-first flow field |
| | Loading Bay | route robots that must not collide | conflict-based search |
| | Cargo | fit odd-shaped crates into a truck | exact cover with dancing links |
| | Paper Round | beat a planned delivery round | simulated annealing |
| opponents | Turf War | fence a robot in before it fences you in | Monte Carlo tree search |
| | Night Watch | catch a thief who plays perfectly | retrograde analysis |
| | Tug of War | push blocks against a robot that looks ahead | alpha-beta search and a transposition table |
| | Smugglers | bluff your way past a guard | counterfactual regret minimisation |
| | Unequal Shares | wall a yard so that your rival cannot | Sprague-Grundy values |
| not knowing | Dead Calm | hunt a submarine by noisy sonar | particle and Bayes filters |
| | Gas Leak | walk past gas you cannot see | constraint propagation and model counting |
| chance and learning | Black Ice | cross ice that makes you slip | value iteration and Q-learning |
| | Infestation | trap pests that breed to get past you | genetic algorithm |
| graphs | Lockdown | seal a vault with few barricades | maximum flow and minimum cut |
| | Bonk | find a flag in a maze you cannot see | Wilson's uniform mazes |
| geometry and physics | Searchlights | cross a yard unseen | visibility polygons and set cover |
| | Tow Line | drag a load on a rope | Verlet integration and constraints |
| | Counterweight | build towers on a seesaw | rigid bodies and sequential impulses |
| many movers | Sheepdog | herd sheep into a pen | flocking with a spatial hash |

## Building

```sh
make test    # rules and algorithms, under AddressSanitizer and UBSan
make bench   # the measurements quoted in the book
make site    # games and book, in book/
```

The tests need a C++17 compiler. The games need
[Emscripten](https://emscripten.org/), and the book
[mdBook](https://rust-lang.github.io/mdBook/). Serve the result over HTTP:

```sh
python3 -m http.server --bind 127.0.0.1 --directory book
```

## Layout

| Directory | What is in it |
|---|---|
| `src/` | the grid, the algorithms and the game rules, with no browser code |
| `web/` | the page that draws the games |
| `snake/` | the Snake game of 2011 and the robots it runs on |
| `tests/` | the tests and the benchmark |
| `doc/` | the book |

## Where it came from

One of my first projects, in the Introduction to Computer Science class CS 201
in 2011, was to make a game of Snake out of robots on a 16 by 16 grid, using a
framework that the class provided. That game is still here and playable. The
course's framework is not: this repository has its own versions of the parts the
game needs.

## License

[MIT](LICENSE).
