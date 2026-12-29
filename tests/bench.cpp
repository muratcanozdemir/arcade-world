// Measurements quoted in the book. `make bench` prints them.
#include <chrono>
#include <cmath>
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

static void sonar()
{
	std::printf("\n## Dead Calm: filters (ms per turn, mean of 20) and distance between beliefs\n");
	for (int side : { 16, 64, 256 }) {
		Grid g(side, side);
		for (int count : { 300, 3000, 30000 }) {
			Rng rng(8);
			ExactFilter exact;
			ParticleFilter cloud;
			exact.reset(g);
			cloud.reset(g, count, rng);
			int ship = g.cell(side / 2, side / 2), sub = g.cell(1, 1);
			double te = 0, tp = 0, apart = 0;
			for (int t = 0; t < 20; t++) {
				sub = SonarModel::move(g, sub, rng);
				double r = SonarModel::range(g, ship, sub);
				double reading = std::max(0.0, r + SonarModel::noise(r) * gaussian(rng));
				auto a = now();
				exact.predict(g);
				exact.update(g, ship, reading);
				te += ms(a);
				a = now();
				cloud.predict(g, rng);
				cloud.update(g, ship, reading, rng);
				tp += ms(a);
				std::vector<double> b = cloud.belief(g);
				for (int c = 0; c < g.size(); c++) apart += std::fabs(exact.belief[c] - b[c]) / 2;
			}
			std::printf("side %3d, %5d particles: exact %.3f, particle %.3f, apart %.2f\n", side, count, te / 20, tp / 20, apart / 20);
		}
	}
}

static void cuts()
{
	std::printf("\n## Lockdown: mean minimum cut and ms, 20 maps\n");
	for (int side : { 16, 64, 256 }) {
		double size = 0, time = 0;
		for (int s = 1; s <= 20; s++) {
			Lockdown game(side, s);
			auto t = now();
			Cut cut(game.grid, game.vault, game.crew);
			time += ms(t);
			size += double(cut.cells.size());
		}
		std::printf("side %3d: cut %.1f, %.2f ms\n", side, size / 20, time / 20);
	}
}

static void pursuits()
{
	std::printf("\n## Night Watch: positions and ms to solve\n");
	for (int side : { 8, 16, 24, 32 }) {
		Grid g(side, side);
		auto t = now();
		Pursuit p(g);
		double time = ms(t);
		int longest = 0;
		for (int a = 0; a < g.size(); a++)
			for (int b = 0; b < g.size(); b++)
				if (a != b && p.guardValue(a, b, 0) != Pursuit::Never) longest = std::max(longest, p.guardValue(a, b, 0));
		std::printf("side %2d: %8d positions, %.1f ms, longest chase %d\n", side, side * side * side * side * 6, time, longest);
	}
}

static void queues()
{
	std::printf("\n## Loading Bay, 20 maps: optimal found, mean cost, mean branches, one-at-a-time\n");
	for (int side : { 8, 16, 32, 64, 256 }) {
		int optimal = 0, failed = 0, dearer = 0;
		double cost = 0, nodes = 0, extra = 0, time = 0;
		for (int s = 1; s <= 20; s++) {
			LoadingBay game(side, s);
			auto t = now();
			Fleet f = conflictSearch(game.grid, game.robots, game.goals, LoadingBay::Limit);
			time += ms(t);
			optimal += f.optimal;
			cost += f.cost;
			nodes += f.nodes;
			if (game.quick.routes.empty()) failed++;
			else if (f.optimal && game.quick.cost > f.cost) dearer++, extra += game.quick.cost - f.cost;
		}
		std::printf("side %3d: %2d/20, cost %.0f, branches %.1f, %.2f ms; one at a time failed %d, dearer %d by %.1f\n",
		            side, optimal, cost / 20, nodes / 20, time / 20, failed, dearer, dearer ? extra / dearer : 0);
	}
}

static void values()
{
	std::printf("\n## Black Ice: value iteration\n");
	for (int side : { 16, 64, 256 }) {
		BlackIce game(side, 1);
		ValueIteration v;
		auto t = now();
		v.solve(*game.ice);
		std::printf("side %3d: %d sweeps, %.1f ms, start worth %.3f\n", side, v.sweeps, ms(t), v.value[game.player]);
	}
	std::printf("Q-learning, 16 x 16, share of cells as good as the best\n");
	BlackIce game(16, 1);
	Rng rng(6);
	long done = 0;
	for (long target : { 1000, 10000, 100000 }) {
		auto t = now();
		for (; done < target; done++) game.learner->episode(*game.ice, rng);
		std::printf("%6ld walks: %.0f%% (%.0f ms)\n", target, 100 * game.agreement(), ms(t));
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
	{   // Dead Calm: sail to the likeliest block, fire when the odds are good.
		for (double sure : { 0.3, 0.0 }) {
			int n[3] = {};
			long ticks = 0;
			for (int s = 1; s <= games; s++) {
				DeadCalm game(24, s);
				int t = 0;
				for (; t < 1000 && game.result == Playing; t++) {
					std::vector<double> b = game.belief();
					int target = int(std::max_element(b.begin(), b.end()) - b.begin());
					double hit = 0;
					for (int c = 0; c < game.grid.size(); c++)
						if (game.inBlast(c)) hit += b[c];
					Dir d = towards(game.grid, game.ship, target);
					if (hit >= sure || d == NoDir) game.act();
					else game.tick(d);
				}
				n[game.result]++;
				ticks += t;
			}
			report(sure > 0 ? "calm, aim" : "calm, any", 24, n, ticks);
		}
	}
	{   // Lockdown: build the minimum cut, nearest cell first.
		int n[3] = {};
		long ticks = 0;
		for (int s = 1; s <= games; s++) {
			Lockdown game(16, s);
			int t = 0;
			for (; t < 2000 && game.result == Playing; t++) {
				std::vector<int> d = distances(game.grid, game.player);
				int next = -1;
				for (int c : game.best)
					if (!game.barricade[c] && (next < 0 || d[c] < d[next])) next = c;
				if (next == game.player) game.act();
				else game.tick(towards(game.grid, game.player, next));
			}
			n[game.result]++;
			ticks += t;
		}
		report("lockdown", 16, n, ticks);
	}
	{   // Night Watch: always step towards the thief.
		int n[3] = {};
		long ticks = 0;
		for (int s = 1; s <= games; s++) {
			NightWatch game(16, s);
			int t = 0;
			for (; t < 2000 && game.result == Playing; t++) game.tick(towards(game.grid, game.guard, game.thief));
			n[game.result]++;
			ticks += t;
		}
		report("watch", 16, n, ticks);
	}
	for (bool careful : { true, false }) {   // Gas Leak: the solver's odds, or a straight line.
		int n[3] = {};
		long ticks = 0;
		for (int s = 1; s <= games; s++) {
			GasLeak game(16, s);
			int t = 0;
			for (; t < 4000 && game.result == Playing; t++) {
				if (!careful) {
					game.tick(towards(game.grid, game.player, game.exit));
					continue;
				}
				// Walk through seen cells to the unseen one with the least risk.
				std::vector<int> from(game.grid.size(), -1), queue(1, game.player);
				from[game.player] = game.player;
				int pick = -1;
				double least = 1e9;
				for (size_t h = 0; h < queue.size(); h++)
					for (int d = 0; d < 4; d++) {
						int c = game.grid.step(queue[h], Dir(d));
						if (c < 0 || from[c] >= 0) continue;
						from[c] = queue[h];
						if (game.seen[c]) {
							queue.push_back(c);
							continue;
						}
						double score = game.solver.chance[c] * 1000 + game.grid.manhattan(c, game.exit) * 0.1;
						if (score < least) least = score, pick = c;
					}
				while (from[pick] != game.player) pick = from[pick];
				for (int d = 0; d < 4; d++)
					if (game.grid.step(game.player, Dir(d)) == pick) {
						game.tick(Dir(d));
						break;
					}
			}
			n[game.result]++;
			ticks += t;
		}
		report(careful ? "gas, odds" : "gas, rush", 16, n, ticks);
	}
	for (bool careful : { true, false }) {   // Black Ice: the best policy, or a straight line.
		int n[3] = {};
		long ticks = 0;
		for (int s = 1; s <= games; s++) {
			BlackIce game(16, s);
			int t = 0;
			for (; t < 1000 && game.result == Playing; t++)
				game.tick(careful ? game.exact.best(*game.ice, game.player)
				                  : towards(game.grid, game.player, game.ice->goal));
			n[game.result]++;
			ticks += t;
		}
		report(careful ? "ice, best" : "ice, rush", 16, n, ticks);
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
	sonar();
	cuts();
	pursuits();
	values();
	queues();
	balance();
}
