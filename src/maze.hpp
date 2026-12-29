// Wilson's algorithm: a maze drawn uniformly from all perfect mazes of a grid.
#pragma once
#include "grid.hpp"

namespace arcade {

// ANCHOR: wilson
// One step() is one move of the random walk, so that the page can show it.
class Wilson {
public:
	std::vector<uint8_t> inMaze;
	std::vector<Dir> exit;   // the way each walked cell was last left
	int from = 0, at = 0;    // start and head of the current walk

	Wilson(Grid &grid, Rng &random)
	    : inMaze(grid.size(), 0), exit(grid.size(), NoDir), g(grid), rng(random)
	{
		g.fill();
		inMaze[rng.below(g.size())] = 1;
		left = g.size() - 1;
		nextWalk();
	}

	bool done() const { return left == 0; }

	void step()
	{
		if (done()) return;
		Dir d;
		int n;
		do {
			d = Dir(rng.below(4));
			n = neighbour(at, d);
		} while (n < 0);
		exit[at] = d;   // overwriting the old exit erases the loop
		at = n;
		if (!inMaze[at]) return;
		for (int c = from; !inMaze[c]; c = neighbour(c, exit[c])) {
			inMaze[c] = 1;
			left--;
			g.setWall(c, exit[c], false);
		}
		if (!done()) nextWalk();
	}

	void run() { while (!done()) step(); }

private:
	Grid &g;
	Rng &rng;
	int left = 0, scan = 0;

	// The walk goes through walls: it is choosing which ones to remove.
	int neighbour(int c, Dir d) const
	{
		int x = g.x(c) + (d == East) - (d == West);
		int y = g.y(c) + (d == North) - (d == South);
		return x < 0 || y < 0 || x >= g.width() || y >= g.height() ? -1 : g.cell(x, y);
	}

	void nextWalk()
	{
		while (inMaze[scan]) scan++;
		from = at = scan;
	}
};
// ANCHOR_END: wilson

}
