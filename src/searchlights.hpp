// Searchlights: cross a yard without being seen. What a lamp lights is found by
// casting rays past the corners of the walls.
#pragma once
#include <cmath>
#include "game.hpp"

namespace arcade {

// ANCHOR: sight
struct Point {
	double x, y;
};

// Sight runs between cell centres, at whole coordinates. Walls lie halfway.
struct Segment {
	Point a, b;
};

// The walls that stand within reach of a cell.
inline std::vector<Segment> wallsNear(const Grid &g, int cell, int reach)
{
	std::vector<Segment> out;
	int cx = g.x(cell), cy = g.y(cell);
	for (int y = std::max(0, cy - reach); y <= std::min(g.height() - 1, cy + reach); y++)
		for (int x = std::max(0, cx - reach); x <= std::min(g.width() - 1, cx + reach); x++) {
			int c = g.cell(x, y);
			// Each wall once: a cell owns its north and east sides, and the border.
			if (g.blocked(c, East)) out.push_back({ { x + 0.5, y - 0.5 }, { x + 0.5, y + 0.5 } });
			if (g.blocked(c, North)) out.push_back({ { x - 0.5, y + 0.5 }, { x + 0.5, y + 0.5 } });
			if (x == 0) out.push_back({ { -0.5, y - 0.5 }, { -0.5, y + 0.5 } });
			if (y == 0) out.push_back({ { x - 0.5, -0.5 }, { x + 0.5, -0.5 } });
		}
	return out;
}

// How far along the ray from p towards (dx, dy) it meets s, or a large number.
inline double hit(Point p, double dx, double dy, const Segment &s)
{
	double ex = s.b.x - s.a.x, ey = s.b.y - s.a.y;
	double cross = dx * ey - dy * ex;
	if (std::fabs(cross) < 1e-12) return 1e18;
	double ax = s.a.x - p.x, ay = s.a.y - p.y;
	double t = (ax * ey - ay * ex) / cross, u = (ax * dy - ay * dx) / cross;
	return t > 0 && u >= -1e-9 && u <= 1 + 1e-9 ? t : 1e18;
}
// ANCHOR_END: sight

// ANCHOR: lamp
// A lamp on a post. It turns an eighth of a circle each turn.
struct Lamp {
	static constexpr int Phases = 8;
	static constexpr double Spread = 0.6;   // radians either side of the middle
	static constexpr int Reach = 6;
	int cell, phase, spin;   // spin is 1 or -1

	double facing(long turn) const
	{
		long step = ((phase + spin * turn) % Phases + Phases) % Phases;
		return step * (2 * M_PI / Phases);
	}
};

// Is the angle within the lamp's cone?
inline bool inCone(double angle, double facing)
{
	double off = std::remainder(angle - facing, 2 * M_PI);
	return std::fabs(off) <= Lamp::Spread;
}

// Is the centre of the cell lit: in reach, in the cone, and no wall between?
inline bool lights(const Grid &g, const Lamp &lamp, long turn, int cell, const std::vector<Segment> &walls)
{
	double dx = g.x(cell) - g.x(lamp.cell), dy = g.y(cell) - g.y(lamp.cell);
	double far = std::sqrt(dx * dx + dy * dy);
	if (cell == lamp.cell) return true;
	if (far > Lamp::Reach || !inCone(std::atan2(dy, dx), lamp.facing(turn))) return false;
	Point from = { double(g.x(lamp.cell)), double(g.y(lamp.cell)) };
	for (const Segment &s : walls)
		if (hit(from, dx / far, dy / far, s) < far) return false;
	return true;
}
// ANCHOR_END: lamp

// ANCHOR: polygon
// The whole lit shape, not only which centres are in it. Its outline can only
// turn where a ray passes the end of a wall, so cast one just before and one
// just after each end, and keep the nearest thing each ray meets.
inline std::vector<Point> litPolygon(const Grid &g, const Lamp &lamp, long turn)
{
	std::vector<Segment> walls = wallsNear(g, lamp.cell, Lamp::Reach + 1);
	Point from = { double(g.x(lamp.cell)), double(g.y(lamp.cell)) };
	double facing = lamp.facing(turn);

	// Angles are kept relative to where the lamp faces, so that sorting works.
	std::vector<double> angles;
	for (int i = 0; i <= 16; i++) angles.push_back(-Lamp::Spread + i * Lamp::Spread / 8);   // the round edge
	for (const Segment &s : walls)
		for (Point end : { s.a, s.b }) {
			double a = std::remainder(std::atan2(end.y - from.y, end.x - from.x) - facing, 2 * M_PI);
			for (double nudge : { -1e-5, 1e-5 })
				if (std::fabs(a + nudge) <= Lamp::Spread) angles.push_back(a + nudge);
		}
	std::sort(angles.begin(), angles.end());

	std::vector<Point> outline;
	for (double a : angles) {
		double dx = std::cos(facing + a), dy = std::sin(facing + a), far = Lamp::Reach;
		for (const Segment &s : walls) far = std::min(far, hit(from, dx, dy, s));
		outline.push_back({ from.x + far * dx, from.y + far * dy });
	}
	return outline;
}
// ANCHOR_END: polygon

class Searchlights : public Game {
public:
	static constexpr int MaxSide = 64;
	std::vector<Lamp> lamps;
	std::vector<std::vector<uint8_t> > lit;   // for each phase, the cells that are lit
	std::vector<uint8_t> post;
	int player = 0, exit, turns = 0, par = -1;
	long turn = 0;
	bool rays = false;

	Searchlights(int size, uint32_t seed) : Game(std::min(size, MaxSide), std::min(size, MaxSide), seed)
	{
		scatter(grid.size() / 14);
		exit = grid.size() - 1;
		place(std::max(1, grid.size() / 40));
		// Put out lamps until there is a way across.
		while ((par = shortest()) < 0 && !lamps.empty()) {
			lamps.pop_back();
			shine();
		}
		if (par < 0) {   // the walls alone shut the way
			Grid open(grid.width(), grid.height());
			grid = open;
			shine();
			par = shortest();
		}
		turns = par + par / 2 + 8;
		focus = player;
		describe();
	}

	void mode() override
	{
		rays = !rays;
		describe();
	}

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir) return;
		int to = grid.step(player, key);
		if (to < 0 || post[to]) return;
		pass(to);
	}
	void act() override
	{
		if (result == Playing) pass(player);
	}

	bool litAt(long when, int cell) const { return lit[when % Lamp::Phases][cell]; }

	// The first move of a shortest unseen way out from here, for the tests.
	bool route(std::vector<int> &cells) const
	{
		const int n = grid.size(), P = Lamp::Phases;
		std::vector<int> from(size_t(n) * P, -1), queue;
		int start = int(turn % P) * n + player;
		from[start] = start;
		queue.push_back(start);
		for (size_t head = 0; head < queue.size(); head++) {
			int state = queue[head], c = state % n, phase = state / n;
			if (c == exit) {
				for (cells.clear(); state != start; state = from[state]) cells.push_back(state % n);
				std::reverse(cells.begin(), cells.end());
				return true;
			}
			// ANCHOR: route
			// A state is a cell and the phase of the lamps. Waiting is a move.
			int next = (phase + 1) % P;
			for (int d = -1; d < 4; d++) {
				int to = d < 0 ? c : grid.step(c, Dir(d));
				if (to < 0 || post[to] || lit[next][to] || from[next * n + to] >= 0) continue;
				from[next * n + to] = state;
				queue.push_back(next * n + to);
			}
			// ANCHOR_END: route
		}
		return false;
	}

protected:
	void draw(Frame &f) override
	{
		for (int c = 0; c < grid.size(); c++) {
			if (!rays && litAt(turn, c)) f.floor[c] = Lit;
			if (overlay && litAt(turn + 1, c)) f.mark(Tint, cx(c), cy(c), 0.25f);
		}
		f.floor[exit] = Pen;
		for (const Lamp &l : lamps) {
			// Only the lamps that can be in view are worth their geometry.
			if (rays && grid.manhattan(l.cell, focus) < 40) {
				f.mark(Fan, cx(l.cell), cy(l.cell));
				for (const Point &p : litPolygon(grid, l, turn)) f.mark(Vertex, float(p.x), float(p.y));
			}
			f.sprite(cx(l.cell), cy(l.cell), Red, NoDir);
		}
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	// ANCHOR: cover
	// Where to stand the lamps: take, again and again, the post that would see
	// the most ground that no lamp yet watches. This is the greedy answer to the
	// question of the art gallery.
	void place(int count)
	{
		std::vector<uint8_t> watched(grid.size(), 0);
		for (int i = 0; i < count; i++) {
			int best = -1, most = 0;
			std::vector<int> gain;
			for (int tries = 0; tries < 24; tries++) {
				int c = rng.below(grid.size());
				if (grid.manhattan(c, 0) <= Lamp::Reach || grid.manhattan(c, exit) < 3) continue;
				std::vector<int> seen = view(c, watched);
				if (int(seen.size()) > most) {
					most = int(seen.size());
					best = c;
					gain.swap(seen);
				}
			}
			if (best < 0) break;
			for (int c : gain) watched[c] = 1;
			lamps.push_back({ best, rng.below(Lamp::Phases), rng.below(2) ? 1 : -1 });
		}
		shine();
	}
	// ANCHOR_END: cover

	std::vector<int> view(int from, const std::vector<uint8_t> &watched) const
	{
		std::vector<Segment> walls = wallsNear(grid, from, Lamp::Reach + 1);
		std::vector<int> out;
		for_reach(from, [&](int c) {
			if (watched[c]) return;
			double dx = grid.x(c) - grid.x(from), dy = grid.y(c) - grid.y(from), far = std::sqrt(dx * dx + dy * dy);
			if (far > Lamp::Reach) return;
			Point p = { double(grid.x(from)), double(grid.y(from)) };
			for (const Segment &s : walls)
				if (far > 0 && hit(p, dx / far, dy / far, s) < far) return;
			out.push_back(c);
		});
		return out;
	}

	template <class F> void for_reach(int from, F f) const
	{
		int x = grid.x(from), y = grid.y(from), r = Lamp::Reach;
		for (int b = std::max(0, y - r); b <= std::min(grid.height() - 1, y + r); b++)
			for (int a = std::max(0, x - r); a <= std::min(grid.width() - 1, x + r); a++) f(grid.cell(a, b));
	}

	// The lit cells of every phase, worked out once.
	void shine()
	{
		lit.assign(Lamp::Phases, std::vector<uint8_t>(grid.size(), 0));
		post.assign(grid.size(), 0);
		for (const Lamp &l : lamps) {
			post[l.cell] = 1;
			std::vector<Segment> walls = wallsNear(grid, l.cell, Lamp::Reach + 1);
			for (int p = 0; p < Lamp::Phases; p++)
				for_reach(l.cell, [&](int c) {
					if (lights(grid, l, p, c, walls)) lit[p][c] = 1;
				});
		}
	}

	int shortest() const
	{
		std::vector<int> cells;
		if (lit[0][0] || !route(cells)) return -1;
		return int(cells.size());
	}

	void pass(int to)
	{
		player = to;
		focus = player;
		turn++;
		turns--;
		if (litAt(turn, player)) result = Lost;
		else if (player == exit) result = Won;
		else if (!turns) result = Lost;
		describe();
	}

	void describe()
	{
		if (result == Won) status = "You slipped out.";
		else if (result == Lost) status = litAt(turn, player) ? "You were seen." : "Dawn came.";
		else status = std::to_string(turns) + " turns to dawn. " + std::to_string(lamps.size()) + " lamps" +
		              (rays ? ", drawn as polygons." : ", drawn by cell.");
	}
};

}
