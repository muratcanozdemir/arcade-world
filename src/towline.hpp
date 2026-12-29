// Tow Line: drag a load on a rope among posts and pools. The rope is a chain of
// points moved by Verlet integration and held together by constraints.
#pragma once
#include <cmath>
#include "game.hpp"

namespace arcade {

// ANCHOR: verlet
// A point keeps where it is and where it was. The difference is its velocity,
// so whatever moves a point to satisfy a constraint also changes its velocity,
// with nothing more to do.
struct Bead {
	double x, y, px, py;
	void drift(double keep)
	{
		double vx = (x - px) * keep, vy = (y - py) * keep;
		px = x;
		py = y;
		x += vx;
		y += vy;
	}
};
// ANCHOR_END: verlet

class Rope {
public:
	static constexpr int Links = 16;
	static constexpr double Link = 0.25;                    // four cells in all
	static constexpr double PostRadius = 0.45, LoadRadius = 0.3;
	static constexpr double Heavy = 4;                      // the load, in beads

	std::vector<Bead> beads;   // the first is tied to the robot, the last is the load
	int passes = 12;           // of the constraints, in each step

	// Lay the rope out from the robot back towards (dx, dy).
	void lay(double x, double y, double dx, double dy)
	{
		beads.clear();
		for (int i = 0; i <= Links; i++) {
			double a = x + dx * Link * i, b = y + dy * Link * i;
			beads.push_back({ a, b, a, b });
		}
	}

	// ANCHOR: solve
	// Move the robot's end to (x, y), let everything else coast, then put right
	// what that broke, over and over.
	void step(const Grid &g, const std::vector<uint8_t> &post, double x, double y)
	{
		beads[0] = { x, y, x, y };
		for (size_t i = 1; i < beads.size(); i++) beads[i].drift(i + 1 == beads.size() ? 0.9 : 0.8);
		for (int pass = 0; pass < passes; pass++) {
			for (int i = 0; i < Links; i++) {
				// A rope pulls but does not push: a slack link is left alone.
				Bead &a = beads[i], &b = beads[i + 1];
				double dx = b.x - a.x, dy = b.y - a.y, d = std::sqrt(dx * dx + dy * dy);
				if (d <= Link) continue;
				// The lighter end gives way more; the robot's end not at all.
				double wa = i == 0 ? 0 : 1, wb = i + 1 == Links ? 1 / Heavy : 1;
				double k = (d - Link) / d / (wa + wb);
				a.x += dx * k * wa;
				a.y += dy * k * wa;
				b.x -= dx * k * wb;
				b.y -= dy * k * wb;
			}
			for (size_t i = 1; i < beads.size(); i++) collide(g, post, beads[i], i + 1 == beads.size() ? LoadRadius : 0);
		}
	}
	// ANCHOR_END: solve

	double length() const
	{
		double sum = 0;
		for (int i = 0; i < Links; i++) sum += std::hypot(beads[i + 1].x - beads[i].x, beads[i + 1].y - beads[i].y);
		return sum;
	}

private:
	// ANCHOR: collide
	// Out of any post, by the shortest way, and inside the yard. A post stands
	// in the middle of a cell, so only the cells around the bead can matter.
	static void collide(const Grid &g, const std::vector<uint8_t> &post, Bead &b, double radius)
	{
		int cx = int(std::floor(b.x + 0.5)), cy = int(std::floor(b.y + 0.5));
		double keep = PostRadius + radius;
		for (int y = std::max(0, cy - 1); y <= std::min(g.height() - 1, cy + 1); y++)
			for (int x = std::max(0, cx - 1); x <= std::min(g.width() - 1, cx + 1); x++) {
				if (!post[g.cell(x, y)]) continue;
				double dx = b.x - x, dy = b.y - y, d = std::sqrt(dx * dx + dy * dy);
				if (d >= keep || d < 1e-9) continue;
				b.x = x + dx * keep / d;
				b.y = y + dy * keep / d;
			}
		b.x = std::max(-0.5 + radius, std::min(b.x, g.width() - 0.5 - radius));
		b.y = std::max(-0.5 + radius, std::min(b.y, g.height() - 0.5 - radius));
	}
	// ANCHOR_END: collide
};

class TowLine : public Game {
public:
	static constexpr int MaxSide = 64;
	static constexpr int Frames = 4;   // ticks for the robot to cross a cell
	std::vector<uint8_t> post, water;
	Rope rope;
	int player, goal;

	TowLine(int size, uint32_t seed)
	    : Game(std::max(12, std::min(size, MaxSide)), std::max(12, std::min(size, MaxSide)), seed)
	{
		// Ground is laid until a driver who keeps wide of everything can do it.
		for (int attempt = 0;; attempt++) {
			lay(std::max(0, 100 - 4 * attempt));
			if (autopilot()) break;
		}
		reset();
		describe();
	}

	void mode() override
	{
		rope.passes = rope.passes > 1 ? 1 : 80;
		describe();
	}

	bool clear(int c) const { return c >= 0 && !post[c] && !water[c]; }
	bool delivered() const
	{
		const Bead &load = rope.beads.back();
		return std::fabs(load.x - grid.x(goal)) <= 1.5 && std::fabs(load.y - grid.y(goal)) <= 1.5;
	}
	bool sunk() const
	{
		const Bead &load = rope.beads.back();
		int x = int(std::floor(load.x + 0.5)), y = int(std::floor(load.y + 0.5));
		return water[grid.cell(std::max(0, std::min(x, grid.width() - 1)), std::max(0, std::min(y, grid.height() - 1)))];
	}

	void tick(Dir key) override
	{
		if (result != Playing) return;
		if (key != NoDir) wanted = key;
		if (!frames && wanted != NoDir) {
			int to = grid.step(player, wanted);
			wanted = NoDir;
			if (clear(to)) {
				from = player;
				player = to;
				frames = Frames;
			}
		}
		advance();
		focus = player;
		if (sunk()) result = Lost;
		else if (delivered()) result = Won;
		describe();
	}

	// The cells a careful driver would take, keeping away from posts and water
	// where it can, and going on past the goal to drag the load onto it.
	std::vector<int> safeRoute() const
	{
		std::vector<int> cost(grid.size(), 1 << 30), next(grid.size(), -1);
		std::vector<std::pair<int, int> > heap;
		auto push = [&](int c, int k) {
			cost[c] = k;
			heap.push_back({ -k, c });
			std::push_heap(heap.begin(), heap.end());
		};
		// The robot ends beyond the goal, further from the start.
		int beyond = grid.cell(std::min(grid.width() - 1, grid.x(goal) + 3), std::min(grid.height() - 1, grid.y(goal) + 3));
		push(beyond, 0);
		while (!heap.empty()) {
			std::pop_heap(heap.begin(), heap.end());
			int k = -heap.back().first, c = heap.back().second;
			heap.pop_back();
			if (k != cost[c]) continue;
			for (int d = 0; d < 4; d++) {
				int n = grid.step(c, Dir(d));
				if (!clear(n)) continue;
				int crowd = 0;
				for (int dy = -1; dy <= 1; dy++)
					for (int dx = -1; dx <= 1; dx++) {
						int x = grid.x(n) + dx, y = grid.y(n) + dy;
						if (x >= 0 && y >= 0 && x < grid.width() && y < grid.height()) crowd += !clear(grid.cell(x, y));
					}
				int price = k + 1 + 6 * crowd;
				if (price < cost[n]) {
					next[n] = c;
					push(n, price);
				}
			}
		}
		std::vector<int> route;
		for (int c = next[player]; c >= 0; c = next[c]) route.push_back(c);
		return route;
	}

protected:
	void draw(Frame &f) override
	{
		for (int c = 0; c < grid.size(); c++) {
			if (water[c]) f.floor[c] = Water;
			if (std::abs(grid.x(c) - grid.x(goal)) <= 1 && std::abs(grid.y(c) - grid.y(goal)) <= 1) f.floor[c] = Pen;
			if (post[c]) f.mark(Dot, cx(c), cy(c), float(Rope::PostRadius));
		}
		for (int i = 0; i < Rope::Links; i++)
			f.mark(Line, float(rope.beads[i].x), float(rope.beads[i].y), float(rope.beads[i + 1].x), float(rope.beads[i + 1].y));
		if (overlay)   // each bead, and the way it is going
			for (const Bead &b : rope.beads) {
				f.mark(Ring, float(b.x), float(b.y), 0.1f);
				f.mark(Line, float(b.x), float(b.y), float(b.x + 8 * (b.x - b.px)), float(b.y + 8 * (b.y - b.py)));
			}
		f.sprite(float(rope.beads[0].x), float(rope.beads[0].y), Yellow, NoDir);
		f.sprite(float(rope.beads.back().x), float(rope.beads.back().y), Green, NoDir);
	}

private:
	int from = 0, frames = 0;
	Dir wanted = NoDir;

	// One tick of motion: the robot part of the way to its cell, then the rope.
	void advance()
	{
		if (frames) frames--;
		double t = 1 - frames / double(Frames);
		double x = cx(from) + (cx(player) - cx(from)) * t, y = cy(from) + (cy(player) - cy(from)) * t;
		rope.step(grid, post, x, y);
	}

	void reset()
	{
		player = from = grid.cell(5, 5);
		frames = 0;
		wanted = NoDir;
		rope.lay(5, 5, -std::sqrt(0.5), -std::sqrt(0.5));
		focus = player;
	}

	void lay(int density)
	{
		post.assign(grid.size(), 0);
		water.assign(grid.size(), 0);
		goal = grid.cell(grid.width() - 5, grid.height() - 5);
		auto keepFree = [&](int c) {
			int x = grid.x(c), y = grid.y(c);
			return (x <= 6 && y <= 6) || (std::abs(x - grid.x(goal)) <= 2 && std::abs(y - grid.y(goal)) <= 2);
		};
		for (int i = 0; i < grid.size() * density / 3000; i++) {   // pools
			int c = rng.below(grid.size()), w = 1 + rng.below(3), h = 1 + rng.below(3);
			for (int y = grid.y(c); y < std::min(grid.height(), grid.y(c) + h); y++)
				for (int x = grid.x(c); x < std::min(grid.width(), grid.x(c) + w); x++)
					if (!keepFree(grid.cell(x, y))) water[grid.cell(x, y)] = 1;
		}
		for (int i = 0; i < grid.size() * density / 2000; i++) {   // posts
			int c = rng.below(grid.size());
			if (!keepFree(c) && !water[c]) post[c] = 1;
		}
	}

	bool autopilot()
	{
		reset();
		std::vector<int> route = safeRoute();
		if (route.empty()) return false;
		int passes = rope.passes;
		for (size_t i = 0; i <= route.size() + 4; i++) {
			if (i < route.size()) {
				from = player;
				player = route[i];
				frames = Frames;
			}
			for (int k = 0; k < Frames; k++) {
				advance();
				if (sunk()) return false;
				if (delivered()) {
					rope.passes = passes;
					return true;
				}
			}
		}
		return false;
	}

	void describe()
	{
		if (result == Won) status = "Delivered.";
		else if (result == Lost) status = "The load went into the water.";
		else {
			int stretch = int((rope.length() / (Rope::Links * Rope::Link) - 1) * 100 + 0.5);
			status = "Bring the green load to the tan pad. " + std::to_string(rope.passes) +
			         (rope.passes > 1 ? " passes" : " pass") + " a step, rope stretched " +
			         std::to_string(std::max(0, stretch)) + "%.";
		}
	}
};

}
