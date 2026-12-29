// Measurements quoted in the book. `make bench` prints them.
#include <chrono>
#include <cstdio>
#include "games.hpp"

using namespace arcade;

static double ms(std::chrono::steady_clock::time_point since)
{
	return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - since).count();
}
static std::chrono::steady_clock::time_point now() { return std::chrono::steady_clock::now(); }

// Traffic: one tick's worth of planning, both ways, as the cars multiply.
static void paths()
{
	std::printf("\n## A* per car against one flow field (cells settled, ms per tick)\n");
	for (int side : { 32, 128, 256 }) {
		Traffic game(side, 1);
		for (int cars : { 1, 8, 60 }) {
			if (cars > int(game.cars.size())) continue;
			AStar astar;
			long settled = 0;
			auto t = now();
			for (int i = 0; i < cars; i++) {
				astar.search(game.grid, game.cars[i], game.player);
				settled += long(astar.expanded.size());
			}
			double a = ms(t);
			t = now();
			std::vector<int> field = distances(game.grid, game.player);
			for (int i = 0; i < cars; i++) downhill(game.grid, field, game.cars[i]);
			double f = ms(t);
			std::printf("side %3d, cars %2d: A* %8ld %7.2f | flow %6d %5.2f\n", side, cars, settled, a, game.grid.size(), f);
		}
	}
}

static void mazes()
{
	std::printf("\n## Wilson (mean random-walk steps and ms, 20 mazes)\n");
	for (int side : { 16, 64, 256 }) {
		Rng rng(1);
		long steps = 0;
		auto t = now();
		for (int i = 0; i < 20; i++) {
			Grid g(side, side);
			Wilson w(g, rng);
			while (!w.done()) { w.step(); steps++; }
		}
		std::printf("side %3d: cells %6d, steps %8ld, %.2f ms\n", side, side * side, steps / 20, ms(t) / 20);
	}
}

static void flocks()
{
	std::printf("\n## Flocking (pairs checked and ms per step)\n");
	for (int n : { 50, 200, 600, 3000 }) {
		int side = int(std::sqrt(n * 20.0));
		for (bool brute : { false, true }) {
			Rng rng(2);
			Flock f;
			f.brute = brute;
			for (int i = 0; i < n; i++)
				f.boids.push_back(Boid{ float(rng.below(side * 10)) / 10, float(rng.below(side * 10)) / 10, 0, 0 });
			auto t = now();
			for (int i = 0; i < 20; i++) f.step(float(side), float(side), 0, 0);
			std::printf("%4d sheep, %s: %8ld pairs, %.3f ms\n", n, brute ? "brute" : "hash ", f.pairs, ms(t) / 20);
		}
	}
}

static void tours()
{
	std::printf("\n## Route length, mean of 100 maps of 64 x 64\n");
	for (int n : { 10, 20, 40 }) {
		Rng rng(3);
		Grid g(64, 64);
		double listed = 0, near = 0, opt = 0;
		for (int t = 0; t < 100; t++) {
			std::vector<int> stops;
			for (int i = 0; i < n; i++) stops.push_back(rng.below(g.size()));
			listed += routeLength(g, 0, stops);
			std::vector<int> route = nearestNeighbour(g, 0, stops);
			near += routeLength(g, 0, route);
			while (twoOptStep(g, 0, route)) {}
			opt += routeLength(g, 0, route);
		}
		std::printf("%2d stops: as listed %.0f, nearest %.0f, then 2-opt %.0f\n", n, listed / 100, near / 100, opt / 100);
	}
}

// ---- can the games be won and lost? Simple players, many seeds. ----
static void balance()
{
	std::printf("\n## Simple players (won/lost/unfinished of 20)\n");
	const int games = 20;
	auto report = [](const char *name, int side, const int *n, long ticks) {
		std::printf("%-9s %3d: %2d/%2d/%2d, mean %ld ticks\n", name, side, n[Won], n[Lost], n[Playing], ticks / 20);
	};
	auto towards = [](const Grid &g, int from, int to) {
		std::vector<int> d = distances(g, to);
		return downhill(g, d, from);
	};

	{   // Traffic: run to the neighbour farthest from every car.
		int n[3] = {};
		long ticks = 0;
		for (int s = 1; s <= games; s++) {
			Traffic game(32, s);
			int t = 0;
			for (; t < 2000 && game.result == Playing; t++) {
				Dir best = NoDir;
				double top = -1e18;
				for (int d = -1; d < 4; d++) {
					int c = d < 0 ? game.player : game.grid.step(game.player, Dir(d));
					if (c < 0) continue;
					std::vector<int> dist = distances(game.grid, c);
					double score = 0;
					for (int car : game.cars) score -= 1.0 / (0.05 + double(dist[car]) * dist[car] * dist[car]);
					for (int w : game.wrecks) if (w == c) score -= 1e9;
					if (score > top) { top = score; best = Dir(d); }
				}
				game.tick(best);
			}
			n[game.result]++;
			ticks += t;
		}
		report("traffic", 32, n, ticks);
	}
	{   // Paperwork: nearest desk first, no 2-opt.
		int n[3] = {};
		long ticks = 0;
		for (int s = 1; s <= games; s++) {
			Paperwork game(32, s);
			int t = 0;
			for (; t < 5000 && game.result == Playing; t++)
				game.tick(towards(game.grid, game.you, nearestNeighbour(game.grid, game.you, game.yours)[0]));
			n[game.result]++;
			ticks += t;
		}
		report("paperwork", 32, n, ticks);
	}
	{   // Sheepdog: get behind the sheep that is farthest from the pen.
		int n[3] = {};
		long ticks = 0;
		for (int s = 1; s <= games; s++) {
			Sheepdog game(32, s);
			int t = 0;
			for (; t < 6000 && game.result == Playing; t++) {
				float px = 31, py = 31, far = -1;
				Boid target = game.flock.boids[0];
				for (const Boid &b : game.flock.boids) {
					float d = (px - b.x) * (px - b.x) + (py - b.y) * (py - b.y);
					if (d > far) { far = d; target = b; }
				}
				float len = std::sqrt(far) + 0.01f;
				int x = std::max(0, std::min(31, int(target.x - 3 * (px - target.x) / len + 0.5f)));
				int y = std::max(0, std::min(31, int(target.y - 3 * (py - target.y) / len + 0.5f)));
				game.tick(towards(game.grid, game.dog, game.grid.cell(x, y)));
			}
			n[game.result]++;
			ticks += t;
		}
		report("sheepdog", 32, n, ticks);
	}
	for (int side : { 16, 64 }) {   // Bonk: depth first, trying the flag's direction first.
		int n[3] = {};
		long ticks = 0;
		for (int s = 1; s <= games; s++) {
			Bonk game(side, s);
			std::vector<uint8_t> visited(game.grid.size(), 0);
			std::vector<int> trail;
			int t = 0;
			for (; t < 100000 && game.result == Playing; t++) {
				int c = game.player;
				visited[c] = 1;
				Dir pick = NoDir;
				int nearest = 1 << 30;
				for (int d = 0; d < 4; d++) {
					int x = game.grid.x(c) + (d == East) - (d == West);
					int y = game.grid.y(c) + (d == North) - (d == South);
					if (game.known[c] >> d & 1 || visited[game.grid.cell(x, y)]) continue;
					int far = game.grid.manhattan(game.grid.cell(x, y), game.flag);
					if (far < nearest) { nearest = far; pick = Dir(d); }
				}
				bool back = pick == NoDir;
				if (back) pick = towards(game.grid, c, trail.back());
				game.tick(pick);
				if (back) trail.pop_back();
				else if (game.player != c) trail.push_back(c);
			}
			n[game.result]++;
			ticks += t;
		}
		report("bonk", side, n, ticks);
	}
	{   // Turf War: a player who picks any legal move.
		int n[3] = {};
		long ticks = 0;
		Rng rng(4);
		auto t0 = now();
		for (int s = 1; s <= games; s++) {
			TurfWar game(24, s);
			int t = 0;
			for (; t < 600 && game.result == Playing; t++) {
				Dir o[4];
				int count = game.turf.moves(o);
				game.tick(o[rng.below(count)]);
			}
			n[game.result]++;
			ticks += t;
		}
		report("turfwar", 24, n, ticks);
		std::printf("MCTS reply: %.1f ms mean at 1500 playouts\n", ms(t0) / double(ticks));
	}
}

int main()
{
	paths();
	mazes();
	flocks();
	tours();
	balance();
}
