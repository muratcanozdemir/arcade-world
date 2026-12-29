# Cargo: dancing links

Fill a truck with odd-shaped crates, leaving no gap. The game tells you as soon
as what you have loaded can no longer be completed.

<iframe src="play/arcade/index.html?game=cargo&size=16" title="Cargo" width="100%" height="860" loading="lazy"></iframe>

Arrows move the crate shown by dots. **T** turns it, and after four turns gives
you the next one. **Space** sets it down, or lifts the crate that is in its way.
**O** rings a place where it can go. **F** changes how the solver searches.

## Exact cover

Make a table with a column for every empty cell and every crate still outside,
and a row for every way a crate can lie. A loading is a set of rows that has
exactly one mark in each column.

```cpp
{{#include ../src/cargo.hpp:load}}
```

## Links that dance

Only the marks are stored, each linked to its neighbours. A node taken out of a
list still points at where it was, so it can put itself back. Searching with
backtracking then never copies the table [1].

```cpp
{{#include ../src/cargo.hpp:links}}
```

```cpp
{{#include ../src/cargo.hpp:cover}}
```

## Which column next?

Every column must be covered, so any can be tried next. Taking the one with the
fewest rows finds dead ends early.

```cpp
{{#include ../src/cargo.hpp:search}}
```

Rows tried to find one loading of an empty truck, means of 20:

| Size | Truck | Fewest first | Columns in order |
|---|---|---|---|
| 8 | 6 × 5 | 38 | 537 |
| 16 | 8 × 6 | 148 | 1,949 |
| 24 | 10 × 8 | 186 | 18,245 |

The tests count the ways of laying dominoes on a 6 × 6 board, and get the known
6,728.

## Can it be won?

Always. The crates are cut out of the full truck, three to five cells each, and
then turned at random.

## Limitations

- The truck is small. The number of loadings to search grows very fast with its
  size.
- The search stops after 200,000 rows and then says that it cannot tell.
- Crates turn but do not flip.

## Exercises

**1.** Why must columns be uncovered in the reverse order?

<details>
<summary>Solution</summary>

Each removed node remembers its neighbours as they were at that moment. Put back
out of order, it would link to nodes that are still out.

</details>

**2.** Why does each crate have a column of its own?

<details>
<summary>Solution</summary>

So that it is used exactly once. Without it one crate could fill two places.

</details>

## References

1. D. E. Knuth, "Dancing links", 2000.
   [arXiv:cs/0011047](https://arxiv.org/abs/cs/0011047)
