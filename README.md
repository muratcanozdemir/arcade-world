# Arcade World

Five small games on a walled grid of up to 256 by 256 cells, each built around
one algorithm, written in C++ and played in the browser. Each game can draw its
algorithm at work.

**[Read the book and play](https://muratcanozdemir.github.io/arcade-world/)**

| Game | You | Algorithm |
|---|---|---|
| Traffic Jam | trick the cars that chase you into crashing | A* and a breadth-first flow field |
| Bonk | find a flag in a maze you cannot see | Wilson's uniform mazes |
| Sheepdog | herd sheep into a pen | flocking with a spatial hash |
| Paperwork | race a rival to every desk | nearest neighbour and 2-opt |
| Turf War | fence a robot in before it fences you in | Monte Carlo tree search |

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
| `web/` | the page that draws the five games |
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
