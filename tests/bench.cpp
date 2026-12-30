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

// ---- the six later games ----
static void tugs()
{
	std::printf("\n## Tug of War: positions searched and ms, mean over 30 positions of a game, side 8\n");
	std::vector<Arena> seen;
	TugOfWar game(8, 1);
	AlphaBeta player;
	for (int t = 0; t < 30 && game.result == Playing; t++) {
		seen.push_back(game.arena);
		Dir d = NoDir;
		player.search(game.arena, 5, &d);
		game.tick(d);
	}
	for (int depth : { 5, 7, 9, 11 }) {
		struct { const char *name; bool prune, remember; } kinds[] = {
			{ "minimax", false, false }, { "alpha-beta", true, false }, { "with table", true, true } };
		for (auto &k : kinds) {
			AlphaBeta search;
			search.prune = k.prune;
			search.remember = k.remember;
			long visited = 0;
			auto t = now();
			for (Arena a : seen) {
				search.search(a, depth);
				visited += search.visited;
			}
			std::printf("depth %2d %-10s: %9ld positions, %8.2f ms\n", depth, k.name, visited / long(seen.size()), ms(t) / double(seen.size()));
		}
	}
}

static void guards()
{
	std::printf("\n## Smugglers: what is left to gain against the average strategies\n");
	for (int rounds : { 10, 100, 1000, 10000 }) {
		Cfr cfr(3);
		cfr.train(rounds);
		double search[4], go[2][4] = {};
		for (int g = 0; g < 3; g++) {
			search[g] = cfr.searches(g);
			go[0][g] = cfr.goes(false, g);
			go[1][g] = cfr.goes(true, g);
		}
		std::printf("%5d rounds: smuggler %.3f, guard holds to %.3f, gap %.3f\n", rounds, cfr.bestSmuggler(search),
		            cfr.bestGuard(go), cfr.bestSmuggler(search) - cfr.bestGuard(go));
	}
	Cfr cfr(3);
	cfr.train(10000);
	for (int g = 0; g < 3; g++)
		std::printf("gate %d: straw %.2f, contraband %.2f, searched %.2f\n", g + 1, cfr.goes(false, g), cfr.goes(true, g), cfr.searches(g));
}

static void lamps()
{
	std::printf("\n## Searchlights: lamps, turns across, ms to build and to draw every polygon\n");
	for (int side : { 16, 32, 64 }) {
		double count = 0, par = 0, build = 0, draw = 0;
		for (int s = 1; s <= 20; s++) {
			auto t = now();
			Searchlights game(side, s);
			build += ms(t);
			count += double(game.lamps.size());
			par += game.par;
			t = now();
			for (const Lamp &l : game.lamps) litPolygon(game.grid, l, 0);
			draw += ms(t);
		}
		std::printf("side %2d: %.1f lamps, %.0f turns, build %.1f ms, polygons %.2f ms\n", side, count / 20, par / 20, build / 20, draw / 20);
	}
}

static void loads()
{
	std::printf("\n## Cargo: rows tried to find one loading of an empty truck, 20 trucks\n");
	for (int side : { 8, 16, 24 })
		for (bool smallest : { true, false }) {
			long visited = 0, gaveUp = 0;
			auto t = now();
			for (int s = 1; s <= 20; s++) {
				Cargo game(side, s);
				game.heuristic = smallest;
				game.judge();
				visited += game.visited;
				gaveUp += game.unknown;
			}
			std::printf("size %2d, %-14s: %7ld rows, %.2f ms, gave up %ld\n", side, smallest ? "fewest first" : "in order",
			            visited / 20, ms(t) / 20, gaveUp);
		}
}

// Set traps on every other cell before the larder, nearest first.
static void trapper(Infestation &game)
{
	int mid = game.grid.width() / 2;
	for (int t = 0; t < 40000 && game.result == Playing; t++) {
		std::vector<int> d = distances(game.grid, game.player);
		int next = -1;
		for (int y = 1; y < 6; y++)
			for (int dx = -3; dx <= 3; dx++) {
				int c = game.grid.cell(mid + dx, y);
				if (((y + dx) & 1) && !game.trap[c] && (next < 0 || d[c] < d[next])) next = c;
			}
		Dir key = NoDir;
		if (game.stock && next >= 0) {
			if (next == game.player) game.act();
			else key = downhill(game.grid, distances(game.grid, next), game.player);
		}
		game.tick(key);
	}
}

static void raids()
{
	std::printf("\n## Infestation: a fixed trapper against bred and random waves (won of 20, mean wave)\n");
	for (bool evolving : { true, false }) {
		int won = 0, waves = 0;
		for (int s = 1; s <= 20; s++) {
			Infestation game(16, s);
			if (!evolving) game.mode();
			trapper(game);
			won += game.result == Won;
			waves += game.wave;
		}
		std::printf("%-7s: %2d/20, wave %.1f\n", evolving ? "bred" : "random", won, waves / 20.0);
	}
}

static void ropes()
{
	std::printf("\n## Tow Line: longest and mean rope length by passes, 10 yards of erratic driving\n");
	for (int passes : { 1, 12, 40, 80 }) {
		Rng rng(71);
		double longest = 0, sum = 0, time = 0;
		long ticks = 0;
		for (int s = 1; s <= 10; s++) {
			TowLine game(16, s);
			game.rope.passes = passes;
			std::fill(game.water.begin(), game.water.end(), uint8_t(0));
			Dir key = North;
			auto t = now();
			for (int i = 0; i < 1200 && game.result == Playing; i++, ticks++) {
				if (rng.below(12) == 0) key = Dir(rng.below(4));
				game.tick(key);
				double r = game.rope.length() / (Rope::Links * Rope::Link);
				longest = std::max(longest, r);
				sum += r;
			}
			time += ms(t);
		}
		std::printf("%2d passes: longest %.3f, mean %.3f, %.4f ms a tick\n", passes, longest, sum / double(ticks), time / double(ticks));
	}
	int won[2] = {};
	for (int careful = 0; careful < 2; careful++)
		for (int s = 1; s <= 20; s++) {
			TowLine game(16, s);
			std::vector<int> route = game.safeRoute();
			int beyond = route.empty() ? game.goal : route.back();
			size_t next = 0;
			for (int t = 0; t < 4000 && game.result == Playing; t++) {
				Dir key = NoDir;
				if (t % TowLine::Frames == 0) {
					if (careful && next < route.size()) {
						for (int d = 0; d < 4; d++)
							if (game.grid.step(game.player, Dir(d)) == route[next]) key = Dir(d);
						next++;
					} else if (!careful) {   // the shortest way past the pad, whatever is near it
						Grid g = game.grid;
						for (int c = 0; c < g.size(); c++)
							if (!game.clear(c))
								for (int d = 0; d < 4; d++) g.setWall(c, Dir(d), true);
						key = downhill(g, distances(g, beyond), game.player);
					}
				}
				game.tick(key);
			}
			won[careful] += game.result == Won;
		}
	std::printf("driver, shortest way %d/20, wide of everything %d/20\n", won[0], won[1]);
}

static void balanceLater()
{
	std::printf("\n## The later games\n");
	for (int side : { 8, 16 })
		for (int rival : { 3, 7 })
			for (int depth : { 3, 7, 9 }) {   // Tug of War: search, with one move in ten at random.
				int won = 0;
				for (int s = 1; s <= 20; s++) {
					TugOfWar game(side, s);
					game.depth = rival;
					AlphaBeta player;
					Rng rng(s * 97 + depth);
					for (int t = 0; t < 400 && game.result == Playing; t++) {
						Dir options[4], d = NoDir;
						int n = game.arena.moves(options);
						if (rng.below(10) == 0) d = options[rng.below(n)];
						else player.search(game.arena, depth, &d);
						game.tick(d);
					}
					won += game.result == Won;
				}
				std::printf("tug side %2d, rival %d, player %d: %2d/20\n", side, rival, depth, won);
			}
	for (bool reading : { false, true })
		for (bool habit : { false, true }) {   // Smugglers: the equilibrium mix, or one gate per load.
			int won = 0;
			double score = 0;
			for (int s = 1; s <= 2000; s++) {
				Smugglers game(16, s);
				if (reading) game.mode();
				Rng rng(s * 31);
				while (game.result == Playing) {
					int gate = game.contraband ? 2 : 0;
					if (!habit) {
						double x = rng.below(10000) / 10000.0, sum = 0;
						for (gate = 0; gate < game.gates - 1; gate++)
							if (x < (sum += game.cfr.goes(game.contraband, gate))) break;
					}
					game.cross(gate);
				}
				won += game.result == Won;
				score += game.score;
			}
			std::printf("smugglers, %s guard, %s: won %.0f%%, mean %.1f\n", reading ? "reading" : "equilibrium",
			            habit ? "habit" : "mixed", won / 20.0, score / 2000);
		}
	int lights = 0, idle = 0;
	for (int s = 1; s <= 20; s++) {
		Searchlights yard(16, s);   // straight for the corner, light or no light
		for (int t = 0; t < 200 && yard.result == Playing; t++)
			yard.tick(downhill(yard.grid, distances(yard.grid, yard.exit), yard.player));
		lights += yard.result == Won;
		Infestation larder(16, s);   // no traps at all
		for (int t = 0; t < 40000 && larder.result == Playing; t++) larder.tick(NoDir);
		idle += larder.result == Won;
	}
	std::printf("searchlights, straight across: %d/20\ninfestation, no traps: %d/20\n", lights, idle);
}

// Unequal Shares: how often a pen's number is nothing, and what it costs.
static void sharesBench()
{
	std::printf("\n## Grundy values\n");
	for (int side : { 8, 32, 128 }) {
		auto t = now();
		Grundy g(side, side);
		double took = ms(t);
		int zero = 0, most = 0;
		for (int w = 1; w <= side; w++)
			for (int h = 1; h <= side; h++) {
				zero += g.of(w, h) == 0;
				most = std::max(most, g.of(w, h));
			}
		std::printf("side %3d: %.3f ms, largest %d, lost pens %d of %d\n", side, took, most, zero, side * side);
	}
	int won = 0;
	for (int s = 1; s <= 200; s++) {   // building anywhere, against the perfect rival
		Shares game(16, s);
		Rng rng(s * 31);
		while (game.result == Playing) {
			std::vector<PenCut> all = cutsOf(game.pens);
			PenCut c = all[rng.below(int(all.size()))];
			const Pen4 &p = game.pens[c.pen];
			game.player = game.grid.cell(p.x + (c.vertical ? c.at - 1 : 0), p.y + (c.vertical ? 0 : c.at - 1));
			game.vertical = c.vertical;
			game.act();
		}
		won += game.result == Won;
	}
	std::printf("building anywhere against the perfect rival: won %d/200\n", won);
}

// Draught: what the lazy ways of playing come to.
static void draughts()
{
	std::printf("\n## Draught (side 16, 40 houses)\n");
	int nothing = 0, everything = 0, shut = 0, windows = 0, random = 0, planned = 0;
	double made = 0, iterations = 0, took = 0, changes = 0;
	for (int s = 1; s <= 40; s++) {
		Draught game(16, s);
		auto t = now();
		game.worthy(Houses[0][s % HouseCount]);
		made += ms(t) / 40;
		size_t n = game.openings.size();
		std::vector<uint8_t> open(n, 1), closed(n, 0), outer(game.initial());
		for (size_t i = 0; i < n; i++)
			if (game.openings[i].window) outer[i] = 1;
		nothing += game.survives(0, game.initial());
		everything += game.survives(0, open);
		shut += game.survives(0, closed);
		windows += game.survives(0, outer);
		Rng rng(s * 31);
		for (int k = 0; k < 5; k++) {
			std::vector<uint8_t> any;
			for (size_t i = 0; i < n; i++) any.push_back(rng.below(2));
			random += game.survives(0, any);
		}
		planned += game.survives(Draught::Grace, game.plan);
		for (size_t i = 0; i < n; i++) changes += (game.plan[i] != game.initial()[i]) / 40.0;
		t = now();
		for (int i = 0; i < 100; i++) {
			game.tick(NoDir);
			iterations += game.air.used / 4000.0;
		}
		took += ms(t) / 4000;
	}
	std::printf("left alone %d, all open %d, all shut %d, windows open %d of 40; random %d of 200; plan %d of 40\n",
	            nothing, everything, shut, windows, random, planned);
	std::printf("doors and windows that the plan changes: %.1f\n", changes);
	std::printf("telling that a house is worth playing %.0f ms; a step %.3f ms, %.0f iterations\n", made, took, iterations);
}

// Paper Round: what each way of ordering the houses costs.
static void rounds(int side)
{
	std::printf("\n## Rounds (mean cost over 20 yards of side %d)\n", side);
	double nearest = 0, annealed[4] = {}, downhillOnly[4] = {}, took[4] = {};
	const int tries[4] = { 1000, 10000, 60000, 300000 };
	for (int s = 1; s <= 20; s++) {
		PaperRound game(side, s);
		const Errands &e = game.errands;
		std::vector<int> order;
		std::vector<uint8_t> seen(e.n, 0);
		for (int at = 0, k = 1; k < e.n; k++) {
			int next = -1;
			for (int i = 1; i < e.n; i++)
				if (!seen[i] && (next < 0 || e.between(at, i) < e.between(at, next))) next = i;
			seen[at = next] = 1;
			order.push_back(next);
		}
		nearest += e.cost(order) / 20.0;
		for (int k = 0; k < 4; k++)
			for (bool hot : { true, false }) {
				Rng rng(s * 97);
				double start = hot ? game.grid.width() * 4.0 : 0;
				Annealer a(e, start, std::pow(0.05 / (game.grid.width() * 4.0), 1.0 / tries[k]));
				auto t = now();
				for (int i = 0; i < tries[k]; i++) a.step(rng);
				if (hot) took[k] += ms(t) / 20;
				(hot ? annealed : downhillOnly)[k] += a.bestCost / 20.0;
			}
	}
	std::printf("nearest house next: %.1f\n", nearest);
	for (int k = 0; k < 4; k++)
		std::printf("%6d changes: annealing %.1f, downhill only %.1f, %.1f ms\n", tries[k], annealed[k], downhillOnly[k], took[k]);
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
	tugs();
	guards();
	lamps();
	loads();
	raids();
	ropes();
	balanceLater();
	sharesBench();
	draughts();
	rounds(16);
	rounds(64);
}
