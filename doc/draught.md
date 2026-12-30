# Draught: fluid simulation

A fire has started in a house full of sleepers. Open and shut its doors and
windows so that the wind takes the smoke out without taking it past them.

<iframe src="play/arcade/index.html?game=draught&size=16" title="Draught" width="100%" height="860" loading="lazy"></iframe>

The fire is red, the sleepers white, and each shows how much smoke they have
breathed, out of 100. Brown bars are doors and blue bars windows. A bar across a
gap is shut. Arrows move you; doors do not stop you. **Space** works the door or
window you walked at. Nothing happens before your first move, so look first.
**O** draws the air's velocity. **F** cuts the pressure solve to one iteration.

## The air

Each side of each cell holds the speed of the air across it, the arrangement of
Harlow and Welch [1]. A wall holds none. A shut door or window lets a little by.
Each step does three things [2].

First, moving air carries its own speed along.

```cpp
{{#include ../src/fluid.hpp:advect}}
```

Second, the air is made to balance. The wind sets the pressure outside each
window, the fire makes gas, and everywhere else what flows into a cell must flow
out. That is one linear equation for each cell, solved by conjugate gradients
[3], starting from the last step's answer.

```cpp
{{#include ../src/fluid.hpp:project}}
```

Third, the smoke rides the flow.

```cpp
{{#include ../src/fluid.hpp:smoke}}
```

This is why one door matters far away: pressure is solved for the whole house at
once, so shutting a door here changes the draught in every room.

## How hard to solve?

Twenty houses of side 16, run for 300 steps.

| Iterations allowed | Worst cell out by | Smoke unaccounted for |
|---|---|---|
| 1 | 0.015 | 11.3% |
| 4 | 0.042 | 2.5% |
| 16 | 0.0001 | 0.0% |
| 200 | 0.0001 | 0.0% |

The first step of a house takes about 100 iterations. After that the last
answer is nearly right, and most steps need none or one.

## Finding houses worth playing

A random house is often dull: opening every window saves everyone, or one door
does. A house is used only if all of these lose:

```cpp
{{#include ../src/draught.hpp:lazy}}
```

and if there is a way to win: a path for the smoke from the fire, through empty
rooms, to a window out of the wind.

```cpp
{{#include ../src/draught.hpp:plan}}
```

Testing a house means running its night many times over, which takes too long to
do while you wait. So it was done beforehand, and the game holds the numbers of
40 such houses for each size.

```cpp
{{#include ../src/draught.hpp:worthy}}
```

Over the 40 houses of side 16: left alone, all opened, all shut, or all windows
opened, none was saved. Setting everything by chance saved 12 of 200 tries. The
plan, carried out after 8 seconds, saved all 40, and changes 5.3 doors and
windows on average.

## Limitations

- The smoke is carried by the simplest upwind rule, which blurs it.
- Heat does not make the smoke rise: the house is seen from above.
- Other ways to win may be easier than the plan.

## Exercises

**1.** Why not simply copy the smoke from where the air came, as is done for the
speed?

<details>
<summary>Solution</summary>

That makes and destroys smoke. Moving it across the sides, out of one cell and
into the next, keeps the total.

</details>

**2.** Why do shut windows leak?

<details>
<summary>Solution</summary>

With no way out at all, the gas the fire makes has nowhere to go, and the
equations have no solution.

</details>

## References

1. F. H. Harlow and J. E. Welch, "Numerical calculation of time-dependent viscous
   incompressible flow of fluid with free surface", *Physics of Fluids*, vol. 8,
   pp. 2182–2189, 1965. [doi:10.1063/1.1761178](https://doi.org/10.1063/1.1761178)
2. J. Stam, "Stable fluids", *SIGGRAPH*, pp. 121–128, 1999.
   [doi:10.1145/311535.311548](https://doi.org/10.1145/311535.311548)
3. M. R. Hestenes and E. Stiefel, "Methods of conjugate gradients for solving
   linear systems", *Journal of Research of the National Bureau of Standards*,
   vol. 49, pp. 409–436, 1952.
   [doi:10.6028/jres.049.044](https://doi.org/10.6028/jres.049.044)
