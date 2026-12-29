# Paper Round: simulated annealing

Call at every house and come home. A red house shows the step by which you should
be there, and every step later costs ten. Your rival, in red, walks a round
planned by annealing. You win by spending no more than a tenth over its cost.

<iframe src="play/arcade/index.html?game=round&size=16" title="Paper Round" width="100%" height="860" loading="lazy"></iframe>

**O** pauses the round and shows the annealing as it runs, with a thermometer on
the western edge. **F** then switches to accepting only improvements.

## Too many orders

Twelve houses can be visited in 479 million orders, and a deadline means that the
shortest is not always the cheapest. Instead of trying them all, start with any
order and keep changing it a little: turn a stretch round [1], or move one house.

Keeping only the changes that help soon stops at an order that no single change
improves. Annealing also keeps some changes that hurt, often while the
"temperature" is high and seldom once it has cooled [2, 3].

```cpp
{{#include ../src/round.hpp:anneal}}
```

```cpp
{{#include ../src/round.hpp:plan}}
```

## Is the heat worth it?

Mean cost over 20 yards, from the same starting order.

| Changes tried | Side 16, annealing | downhill only | Side 64, annealing | downhill only |
|---|---|---|---|---|
| 1,000 | 70.0 | 70.3 | 547.3 | 548.3 |
| 10,000 | 69.2 | 70.2 | 416.9 | 422.9 |
| 60,000 | 68.8 | 70.2 | 401.2 | 422.3 |
| 300,000 | 68.7 | 70.2 | 396.8 | 422.3 |

On a small yard there is little to gain. On a large one, with 30 houses, going
downhill stops improving while annealing goes on. Walking to the nearest house
next, the obvious way, cost 260.7 and 3305.2.

## How good is it?

With seven houses, where every order can be tried, annealing found the cheapest
in 10 of 10 yards. With more it gives no promise.

## Limitations

- The rival plans once, before you start.
- Each change costs a whole walk round the order. Working out only what changed
  would be faster, but the deadlines make that harder.

## Exercises

**1.** A change makes the round 5 steps worse at temperature 5. How likely is it
to be kept?

<details>
<summary>Solution</summary>

e<sup>−5/5</sup>, about 37%.

</details>

**2.** Why keep the best order seen, as well as the current one?

<details>
<summary>Solution</summary>

Because the current one is allowed to get worse.

</details>

## References

1. G. A. Croes, "A method for solving traveling-salesman problems", *Operations
   Research*, vol. 6, no. 6, pp. 791–812, 1958.
   [doi:10.1287/opre.6.6.791](https://doi.org/10.1287/opre.6.6.791)
2. N. Metropolis, A. W. Rosenbluth, M. N. Rosenbluth, A. H. Teller and
   E. Teller, "Equation of state calculations by fast computing machines",
   *Journal of Chemical Physics*, vol. 21, pp. 1087–1092, 1953.
   [doi:10.1063/1.1699114](https://doi.org/10.1063/1.1699114)
3. S. Kirkpatrick, C. D. Gelatt and M. P. Vecchi, "Optimization by simulated
   annealing", *Science*, vol. 220, pp. 671–680, 1983.
   [doi:10.1126/science.220.4598.671](https://doi.org/10.1126/science.220.4598.671)
