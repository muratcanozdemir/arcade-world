# Snake, 2011

This was one of my first projects, in the Introduction to Computer Science class
CS 201 in 2011. The class provided a small windowing framework and a library of
robots. The task here was to make a game of Snake out of those robots: walls,
running into yourself, lives and points.

<iframe src="play/index.html" title="Arcade World: Snake" width="100%" height="640" loading="lazy"></iframe>

The snake is six robots. The tail follows because each robot steps into the
cell that the one in front of it has just left:

```cpp
{{#include ../snake/robots.cpp:follow}}
```

The game itself, `snake/snake.cpp`, is the code of 2011 with a few bugs fixed.
It ran on Win32, on the course's framework. That framework is not part of this
repository: the robots here are a new version drawn on a canvas, with new walls,
and Emscripten's Asyncify lets the old blocking loop keep its `Sleep` calls.
