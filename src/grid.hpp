// A walled grid of any size up to 256 x 256. y grows northwards.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace arcade {

enum Dir { NoDir = -1, East = 0, West = 1, North = 2, South = 3 };
inline Dir opposite(Dir d) { return Dir(d ^ 1); }

// ANCHOR: rng
// Seeded, so that a game can be replayed and a test can fail twice.
struct Rng {
	uint32_t state;
	explicit Rng(uint32_t seed) : state(seed ? seed : 1) {}
	uint32_t next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return state;
	}
	int below(int n) { return int(next() % uint32_t(n)); }
};
// ANCHOR_END: rng

// ANCHOR: grid
class Grid {
public:
	static constexpr int MaxSide = 256;

	Grid(int width, int height)
	    : w(std::max(4, std::min(width, MaxSide))), h(std::max(4, std::min(height, MaxSide))),
	      walls(size_t(w) * h, 0)
	{
		for (int x = 0; x < w; x++) {
			walls[cell(x, 0)] |= 1 << South;
			walls[cell(x, h - 1)] |= 1 << North;
		}
		for (int y = 0; y < h; y++) {
			walls[cell(0, y)] |= 1 << West;
			walls[cell(w - 1, y)] |= 1 << East;
		}
	}

	int width() const { return w; }
	int height() const { return h; }
	int size() const { return w * h; }
	int cell(int x, int y) const { return y * w + x; }
	int x(int c) const { return c % w; }
	int y(int c) const { return c / w; }
	uint8_t mask(int c) const { return walls[c]; }
	bool blocked(int c, Dir d) const { return walls[c] >> d & 1; }

	// The neighbour of c, or -1 if a wall is in the way.
	int step(int c, Dir d) const
	{
		if (blocked(c, d)) return -1;
		const int offset[] = { 1, -1, w, -w };
		return c + offset[d];
	}

	// A wall belongs to both cells that it separates. The border stays.
	void setWall(int c, Dir d, bool on)
	{
		int cx = x(c) + (d == East) - (d == West);
		int cy = y(c) + (d == North) - (d == South);
		if (cx < 0 || cy < 0 || cx >= w || cy >= h) return;
		int other = cell(cx, cy);
		if (on) {
			walls[c] |= 1 << d;
			walls[other] |= 1 << opposite(d);
		} else {
			walls[c] &= ~(1 << d);
			walls[other] &= ~(1 << opposite(d));
		}
	}

	void fill() { std::fill(walls.begin(), walls.end(), uint8_t(15)); }
	int manhattan(int a, int b) const { return std::abs(x(a) - x(b)) + std::abs(y(a) - y(b)); }

private:
	int w, h;
	std::vector<uint8_t> walls;
};
// ANCHOR_END: grid

}
