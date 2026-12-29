// What every game shares. No browser code here: the page draws a Frame.
#pragma once
#include <memory>
#include <string>
#include "grid.hpp"

namespace arcade {

enum Result { Playing = 0, Won = 1, Lost = 2 };
enum Colour { Yellow, Red, Blue, Green, Grey, White };
// Crate0 is the first of six colours, for crates that lie side by side.
enum Floor : uint8_t { Plain, Pen, YourFence, RivalFence, Water, Gas, Seen, Vault, Barricade, Lit, Crate0 };
// A Fan is the apex of a filled shape; the Vertex marks after it go round it.
enum Mark { Tint, Dot, Line, Ring, Text, Fan, Vertex };

struct Frame {
	std::vector<uint8_t> floor;   // a Floor per cell
	std::vector<uint8_t> walls;   // bit per side, as in Grid
	std::vector<float> sprites;   // x, y, colour, direction
	std::vector<float> marks;     // kind, x, y, a, b
	void sprite(float x, float y, int colour, int dir)
	{
		sprites.insert(sprites.end(), { x, y, float(colour), float(dir) });
	}
	void mark(int kind, float x, float y, float a = 0, float b = 0)
	{
		marks.insert(marks.end(), { float(kind), x, y, a, b });
	}
};

class Game {
public:
	Grid grid;
	Rng rng;
	Result result = Playing;
	bool overlay = false;
	std::string status;
	int focus = 0;   // the cell the camera follows

	Game(int w, int h, uint32_t seed) : grid(w, h), rng(seed) {}
	virtual ~Game() {}
	virtual void tick(Dir key) = 0;
	virtual void mode() {}
	virtual void act() {}   // the space bar
	virtual void rotate() {}   // the T key

	void frame(Frame &f)
	{
		f.floor.assign(grid.size(), 0);
		f.walls.resize(grid.size());
		for (int c = 0; c < grid.size(); c++) f.walls[c] = grid.mask(c);
		f.sprites.clear();
		f.marks.clear();
		draw(f);
	}

protected:
	virtual void draw(Frame &f) = 0;
	float cx(int c) const { return float(grid.x(c)); }
	float cy(int c) const { return float(grid.y(c)); }

	// Short random walls, for the games that want cover.
	void scatter(int count)
	{
		for (int i = 0; i < count; i++) {
			int c = rng.below(grid.size());
			Dir side = Dir(rng.below(4));
			int length = 1 + rng.below(4);
			for (int k = 0; k < length; k++) {
				grid.setWall(c, side, true);
				int x = grid.x(c) + (side >= North), y = grid.y(c) + (side < North);
				if (x >= grid.width() || y >= grid.height()) break;
				c = grid.cell(x, y);
			}
		}
	}
};

}
