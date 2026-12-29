# Running it yourself

You need a C++17 compiler for the tests, Emscripten for the games, and
[mdBook](https://rust-lang.github.io/mdBook/) for the book. From the root of the
repository:

```sh
make test    # the rules and algorithms, with AddressSanitizer and UBSan
make bench   # the measurements quoted in these pages
make site    # the games and the book, in book/
```

Serve `book/` over HTTP, for example with
`python3 -m http.server --bind 127.0.0.1 --directory book`. A browser will not
load WebAssembly from a file.

| Directory | What is in it |
|---|---|
| `src/` | the grid, the algorithms and the rules of the nineteen games |
| `web/` | the page that draws them |
| `snake/` | the Snake game of 2011 and the robots it runs on |
| `tests/` | the tests, and the program behind `make bench` |
| `doc/` | this book |

The times in these pages are from a native build with `-O2` on an 18-core
machine, using one core. They are not browser times. Counts of cells, pairs and
steps come from seeded runs and repeat exactly.
