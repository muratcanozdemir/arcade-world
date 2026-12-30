#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <algorithm>
#include "games.hpp"

using namespace arcade;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("%s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static void grid()
{
	Grid g(1000, 2);
	CHECK(g.width() == 256 && g.height() == 4);
	g.setWall(g.cell(3, 1), East, true);
	CHECK(g.blocked(g.cell(4, 1), West) && g.step(g.cell(3, 1), East) < 0);
	g.setWall(0, West, false);   // the border cannot be removed
	CHECK(g.blocked(0, West));
}

static void paths()
{
	Rng rng(7);
	AStar astar;
	for (int trial = 0; trial < 200; trial++) {
		Grid g(20, 14);
		for (int i = 0; i < 120; i++) g.setWall(rng.below(g.size()), Dir(rng.below(4)), true);
		int from = rng.below(g.size()), to = rng.below(g.size());
		std::vector<int> dist = distances(g, to);
		Dir d = astar.search(g, from, to);
		if (from == to) continue;
		if (dist[from] < 0) {
			CHECK(d == NoDir);
			continue;
		}
		CHECK(astar.length(to) == dist[from]);
		CHECK(d != NoDir && dist[g.step(from, d)] == dist[from] - 1);
		CHECK(dist[g.step(from, downhill(g, dist, from))] == dist[from] - 1);
	}
}

static void mazes()
{
	Rng rng(3);
	for (int side : { 4, 16, 100 }) {
		Grid g(side, side);
		Wilson(g, rng).run();
		int passages = 0;
		for (int c = 0; c < g.size(); c++) passages += (g.step(c, East) >= 0) + (g.step(c, North) >= 0);
		CHECK(passages == g.size() - 1);   // with every cell reachable, a tree
		for (int d : distances(g, 0)) CHECK(d >= 0);
	}
	// A 4 x 4 grid has 100352 spanning trees, too many to count here. By
	// symmetry each of the four corners is a leaf equally often.
	int leaves[4] = { 0, 0, 0, 0 };
	for (int t = 0; t < 4000; t++) {
		Grid g(4, 4);
		Wilson(g, rng).run();
		int corners[4] = { g.cell(0, 0), g.cell(3, 0), g.cell(0, 3), g.cell(3, 3) };
		for (int i = 0; i < 4; i++) {
			int open = 0;
			for (int d = 0; d < 4; d++) open += g.step(corners[i], Dir(d)) >= 0;
			leaves[i] += open == 1;
		}
	}
	for (int i = 1; i < 4; i++) CHECK(std::abs(leaves[i] - leaves[0]) < 200);
}

static void flocking()
{
	Rng rng(11);
	Flock a;
	for (int i = 0; i < 300; i++) a.boids.push_back(Boid{ float(rng.below(400)) / 10, float(rng.below(400)) / 10, 0, 0 });
	Flock b = a;
	b.brute = true;
	a.step(40, 40, 20, 20);
	b.step(40, 40, 20, 20);
	for (size_t i = 0; i < a.boids.size(); i++) {
		CHECK(std::fabs(a.boids[i].x - b.boids[i].x) < 1e-3f && std::fabs(a.boids[i].y - b.boids[i].y) < 1e-3f);
	}
	CHECK(a.pairs < b.pairs);
}

static void searching()
{
	// The side to move can walk into a one-cell pocket, or into open ground.
	Turf t(8, 8);
	int me = t.pos[0];
	t.grid.setWall(me - 1, West, true);
	t.grid.setWall(me - 1, North, true);
	t.grid.setWall(me - 1, South, true);
	Turf before = t;
	Mcts search;
	Rng rng(9);
	CHECK(search.choose(t, 2000, rng) != West);
	CHECK(t.owner == before.owner && t.turn == before.turn && t.pos[0] == me);
}

static void deadcalm()
{
	// With many particles the two filters believe nearly the same.
	Grid g(12, 12);
	g.setWall(g.cell(5, 5), East, true);
	Rng rng(21);
	ExactFilter exact;
	ParticleFilter cloud;
	exact.reset(g);
	cloud.reset(g, 200000, rng);
	int ship = g.cell(2, 3), sub = g.cell(9, 8);
	for (int t = 0; t < 8; t++) {
		sub = SonarModel::move(g, sub, rng);
		ship = g.step(ship, t % 2 ? East : North);
		double r = SonarModel::range(g, ship, sub);
		double reading = std::max(0.0, r + SonarModel::noise(r) * gaussian(rng));
		exact.predict(g);
		cloud.predict(g, rng);
		exact.update(g, ship, reading);
		cloud.update(g, ship, reading, rng);
		std::vector<double> b = cloud.belief(g);
		double total = 0, apart = 0;
		for (int c = 0; c < g.size(); c++) {
			total += exact.belief[c];
			apart += std::fabs(exact.belief[c] - b[c]);
		}
		CHECK(std::fabs(total - 1) < 1e-9);
		CHECK(apart / 2 < 0.05);
	}
	DeadCalm game(16, 3);
	game.sub = game.ship + 1;
	game.act();
	CHECK(game.result == Won);
}

static void lockdown()
{
	for (uint32_t seed = 1; seed <= 30; seed++) {
		Lockdown game(8, seed);
		CHECK(!game.best.empty() && game.open());
		for (int c : game.best) game.barricade[c] = 1;
		CHECK(!game.open());
		// No smaller set of cells will do.
		std::fill(game.barricade.begin(), game.barricade.end(), uint8_t(0));
		std::vector<int> free;
		for (int c = 0; c < game.grid.size(); c++)
			if (!game.vault[c] && std::find(game.crew.begin(), game.crew.end(), c) == game.crew.end()) free.push_back(c);
		int k = int(game.best.size()) - 1;
		if (k > 3) continue;   // too many sets to try them all
		std::vector<int> pick(free.size(), 0);
		std::fill(pick.end() - k, pick.end(), 1);
		do {
			for (size_t i = 0; i < free.size(); i++) game.barricade[free[i]] = uint8_t(pick[i]);
			CHECK(game.open());
		} while (std::next_permutation(pick.begin(), pick.end()));
	}
}

static void nightwatch()
{
	// Every value must agree with the values one move on.
	Grid g(7, 6);
	g.setWall(g.cell(2, 2), East, true);
	g.setWall(g.cell(3, 3), North, true);
	Pursuit p(g);
	for (int a = 0; a < g.size(); a++)
		for (int b = 0; b < g.size(); b++)
			for (int phase = 0; phase < 3 && a != b; phase++) {
				int out[5], best = Pursuit::Never;
				for (int i = 0, m = p.options(a, out); i < m; i++) {
					int v = out[i] == b ? 0 : p.thiefValue(out[i], b, phase);
					if (v < Pursuit::Never) best = std::min(best, v + 1);
				}
				CHECK(p.guardValue(a, b, phase) == best);
				int worst = 0;
				if (phase == Pursuit::Rest) worst = p.guardValue(a, b, 0);
				else
					for (int i = 0, m = p.options(b, out); i < m; i++)
						if (out[i] != a) worst = std::max(worst, p.guardValue(a, out[i], phase + 1));
				CHECK(p.thiefValue(a, b, phase) == worst);
			}
	// Both playing their best, the capture takes exactly as long as promised.
	for (int size : { 8, 16, 32 })
		for (uint32_t seed = 1; seed <= (size < 32 ? 5u : 1u); seed++) {
			NightWatch game(size, seed);
			int promised = game.solved->guardValue(game.guard, game.thief, 0), taken = 0;
			for (; game.result == Playing && taken < promised; taken++) {
				int to = game.solved->guardMove(game.guard, game.thief, game.phase);
				Dir d = NoDir;
				for (int i = 0; i < 4; i++)
					if (game.grid.step(game.guard, Dir(i)) == to) d = Dir(i);
				if (d == NoDir) game.act();
				else game.tick(d);
			}
			CHECK(game.result == Won && taken == promised);
		}
}

static void gasleak()
{
	// Against every one of the 2^16 ways of laying gas in 16 cells.
	Rng rng(31);
	for (int trial = 0; trial < 40; trial++) {
		const int n = 16;
		const double density = 0.2;
		int truth = 0;
		for (int c = 0; c < n; c++) truth |= (rng.below(5) == 0) << c;
		std::vector<Constraint> constraints;
		for (int k = 0; k < 7; k++) {
			Constraint con{ {}, 0 };
			for (int c = 0; c < n; c++)
				if (rng.below(4) == 0) {
					con.cells.push_back(c);
					con.gas += truth >> c & 1;
				}
			constraints.push_back(con);
		}
		double total = 0, with[n] = { 0 };
		for (int world = 0; world < 1 << n; world++) {
			bool fits = true;
			for (const Constraint &con : constraints) {
				int count = 0;
				for (int c : con.cells) count += world >> c & 1;
				fits = fits && count == con.gas;
			}
			if (!fits) continue;
			double weight = 1;
			for (int c = 0; c < n; c++) weight *= world >> c & 1 ? density : 1 - density;
			total += weight;
			for (int c = 0; c < n; c++)
				if (world >> c & 1) with[c] += weight;
		}
		Deduction d;
		d.solve(n, constraints, {}, density);
		CHECK(d.complete);
		for (int c = 0; c < n; c++) {
			CHECK(std::fabs(d.chance[c] - with[c] / total) < 1e-9);
			bool certain = with[c] == 0 || std::fabs(with[c] - total) < 1e-12 * total;
			CHECK(bool(d.proven[c]) == certain);
		}
	}
}

static void blackice()
{
	BlackIce game(8, 5);
	const Ice &ice = *game.ice;
	// No move is worth more than its cell, and the best is worth just that.
	for (int c = 0; c < ice.grid.size(); c++) {
		if (ice.over(c)) continue;
		double best = 0;
		for (int d = 0; d < 4; d++) best = std::max(best, ValueIteration::worth(ice, game.exact.value, c, Dir(d)));
		CHECK(std::fabs(best - game.exact.value[c]) < 1e-5);
	}
	// Every map can be crossed: the goal is worth something from the start.
	for (int size : { 8, 16 })
		for (uint32_t seed = 1; seed <= 100; seed++) {
			BlackIce map(size, seed);
			CHECK(map.exact.value[map.player] > 0);
		}
	// Experience leads to much the same choices.
	Rng rng(17);
	double before = game.agreement();
	for (int i = 0; i < 40000; i++) game.learner->episode(ice, rng);
	CHECK(game.agreement() > 0.85 && game.agreement() > before);
}

// The least total time, by Dijkstra over where all the robots are at once and
// which of them have stopped for good.
static int jointCost(const Grid &g, const std::vector<int> &starts, const std::vector<int> &goals)
{
	typedef std::pair<std::vector<int>, int> State;   // cells, stopped bits
	std::map<State, int> cost;
	std::set<std::pair<int, State> > open;
	auto offer = [&](const State &s, int c) {
		auto it = cost.find(s);
		if (it != cost.end() && it->second <= c) return;
		if (it != cost.end()) open.erase({ it->second, s });
		cost[s] = c;
		open.insert({ c, s });
	};
	const int k = int(starts.size());
	offer({ starts, 0 }, 0);
	while (!open.empty()) {
		int c = open.begin()->first;
		State s = open.begin()->second;
		open.erase(open.begin());
		if (s.second == (1 << k) - 1) return c;
		int moving = 0;
		for (int i = 0; i < k; i++) {
			if (!(s.second >> i & 1)) {
				moving++;
				if (s.first[i] == goals[i]) offer({ s.first, s.second | 1 << i }, c);
			}
		}
		std::vector<int> choice(k, 0);
		while (true) {
			std::vector<int> next(k);
			bool ok = true;
			for (int i = 0; i < k; i++) {
				next[i] = choice[i] ? g.step(s.first[i], Dir(choice[i] - 1)) : s.first[i];
				ok = ok && next[i] >= 0 && !((s.second >> i & 1) && choice[i]);
			}
			for (int i = 0; ok && i < k; i++)
				for (int j = i + 1; j < k; j++)
					ok = ok && next[i] != next[j] && !(next[i] == s.first[j] && next[j] == s.first[i]);
			if (ok) offer({ next, s.second }, c + moving);
			int i = 0;
			while (i < k && ++choice[i] == 5) choice[i++] = 0;
			if (i == k) break;
		}
	}
	return -1;
}

static void loadingbay()
{
	Rng rng(41);
	int solved = 0;
	for (int trial = 0; trial < 60; trial++) {
		Grid g(4, 4);
		for (int i = 0; i < 5; i++) g.setWall(rng.below(g.size()), Dir(rng.below(4)), true);
		std::vector<int> starts, goals;
		int k = 2 + trial % 2;
		while (int(starts.size()) < k) {
			int c = rng.below(g.size());
			if (std::find(starts.begin(), starts.end(), c) == starts.end()) starts.push_back(c);
		}
		while (int(goals.size()) < k) {
			int c = rng.below(g.size());
			if (std::find(goals.begin(), goals.end(), c) == goals.end()) goals.push_back(c);
		}
		Fleet f = conflictSearch(g, starts, goals, 4000);
		if (!f.optimal) continue;
		solved++;
		CHECK(firstConflict(f.routes).a < 0);
		CHECK(f.cost == jointCost(g, starts, goals));
		Fleet q = prioritised(g, starts, goals);
		CHECK(q.routes.empty() || (firstConflict(q.routes).a < 0 && q.cost >= f.cost));
	}
	CHECK(solved > 40);
	// The solver's own plan, given as orders, wins.
	for (int size : { 8, 16, 32 })
		for (uint32_t seed = 1; seed <= 5; seed++) {
			LoadingBay game(size, seed);
			CHECK(game.best.optimal);
			for (int t = 1; game.result == Playing && t <= game.turns; t++)
				for (size_t i = 0; i < game.robots.size() && game.result == Playing; i++) {
					int from = cellAt(game.best.routes[i], t - 1), to = cellAt(game.best.routes[i], t);
					Dir d = NoDir;
					for (int j = 0; j < 4; j++)
						if (from != to && game.grid.step(from, Dir(j)) == to) d = Dir(j);
					if (d == NoDir) game.act();
					else game.tick(d);
				}
			CHECK(game.result == Won);
		}
}

static void tugofwar()
{
	// Pruning and remembering must not change the answer, only the work.
	Rng rng(51);
	Arena arena(8, 8);
	AlphaBeta full, pruned, table;
	full.prune = full.remember = false;
	pruned.remember = false;
	long whole = 0, cut = 0;
	for (int t = 0; t < 60; t++) {
		Dir options[4];
		int n = arena.moves(options);
		Dir d = n ? options[rng.below(n)] : NoDir;
		// A move taken back leaves no trace.
		Arena before = arena;
		Arena::Undo u = arena.make(d);
		arena.unmake(u);
		CHECK(arena.hash == before.hash && arena.block == before.block && arena.turn == before.turn &&
		      arena.pos[0] == before.pos[0] && arena.pos[1] == before.pos[1] && arena.score[0] == before.score[0]);
		arena.make(d);
		int value = full.search(arena, 6);
		CHECK(pruned.search(arena, 6) == value);
		CHECK(table.search(arena, 6) == value);
		whole += full.visited;
		cut += pruned.visited;
		if (arena.score[0] >= arena.need || arena.score[1] >= arena.need) arena = Arena(8, 8);
	}
	CHECK(cut * 3 < whole);
	// A block pushed into the top row counts for you.
	Arena goal(8, 8);
	std::fill(goal.block.begin(), goal.block.end(), uint8_t(0));
	goal.block[goal.grid.cell(3, 6)] = 1;
	goal.pos[0] = goal.grid.cell(3, 5);
	goal.pos[1] = goal.grid.cell(0, 0);
	goal.make(North);
	CHECK(goal.score[0] == 1 && goal.score[1] == 0 && !goal.block[goal.grid.cell(3, 7)]);
}

static void smugglers()
{
	// At an equilibrium neither side gains by changing: what the best smuggler
	// gets from this guard is what the best guard allows this smuggler.
	for (int gates : { 3, 4 }) {
		Cfr cfr(gates);
		cfr.train(20000);
		double search[4], go[2][4] = {};
		for (int g = 0; g < gates; g++) {
			search[g] = cfr.searches(g);
			go[0][g] = cfr.goes(false, g);
			go[1][g] = cfr.goes(true, g);
		}
		double high = cfr.bestSmuggler(search), low = cfr.bestGuard(go);
		CHECK(high >= low - 1e-9 && high - low < 0.02);
	}
	// A habit costs more against a guard who studies it.
	int total[2] = { 0, 0 };
	for (uint32_t seed = 1; seed <= 50; seed++)
		for (int reading = 0; reading < 2; reading++) {
			Smugglers game(16, seed);
			if (reading) game.mode();
			while (game.result == Playing) game.cross(game.contraband ? 2 : 0);
			total[reading] += game.score;
		}
	CHECK(total[1] < total[0]);
}

static bool inside(const std::vector<Point> &poly, double x, double y)
{
	bool in = false;
	for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++)
		if ((poly[i].y > y) != (poly[j].y > y) &&
		    x < (poly[j].x - poly[i].x) * (y - poly[i].y) / (poly[j].y - poly[i].y) + poly[i].x)
			in = !in;
	return in;
}

static void searchlights()
{
	// The polygon must hold the same cell centres as the direct test.
	Rng rng(61);
	int compared = 0, litCells = 0, wrong = 0;
	for (int trial = 0; trial < 200; trial++) {
		Grid g(16, 16);
		for (int i = 0; i < 40; i++) g.setWall(rng.below(g.size()), Dir(rng.below(4)), true);
		Lamp lamp = { rng.below(g.size()), rng.below(Lamp::Phases), 1 };
		std::vector<Segment> walls = wallsNear(g, lamp.cell, Lamp::Reach + 1);
		std::vector<Point> poly = litPolygon(g, lamp, 0);
		poly.push_back({ double(g.x(lamp.cell)), double(g.y(lamp.cell)) });
		for (int c = 0; c < g.size(); c++) {
			double dx = g.x(c) - g.x(lamp.cell), dy = g.y(c) - g.y(lamp.cell), far = std::hypot(dx, dy);
			// Leave out the apex, and what lies on an edge of the shape.
			double off = std::fabs(std::remainder(std::atan2(dy, dx) - lamp.facing(0), 2 * M_PI));
			if (c == lamp.cell || std::fabs(far - Lamp::Reach) < 0.1 || std::fabs(off - Lamp::Spread) < 0.03) continue;
			bool direct = lights(g, lamp, 0, c, walls);
			// A sight line through the very end of a wall counts as blocked, but
			// a centre there is on the outline.
			bool grazes = false;
			for (const Segment &s : walls)
				for (Point e : { s.a, s.b }) {
					double ex = e.x - g.x(lamp.cell), ey = e.y - g.y(lamp.cell);
					grazes |= far > 0 && std::fabs(ex * dy - ey * dx) / far < 1e-3 && ex * dx + ey * dy > 0 &&
					          std::hypot(ex, ey) < far;
				}
			if (grazes) continue;
			compared++;
			litCells += direct;
			wrong += inside(poly, g.x(c), g.y(c)) != direct;
		}
	}
	CHECK(compared > 30000 && litCells > 1000 && wrong == 0);
	// Every yard can be crossed unseen, in the number of turns promised.
	for (int size : { 8, 16, 32 })
		for (uint32_t seed = 1; seed <= 20; seed++) {
			Searchlights game(size, seed);
			std::vector<int> cells;
			CHECK(game.route(cells) && int(cells.size()) == game.par);
			for (int to : cells) {
				Dir d = NoDir;
				for (int i = 0; i < 4; i++)
					if (game.grid.step(game.player, Dir(i)) == to) d = Dir(i);
				if (d == NoDir) game.act();
				else game.tick(d);
			}
			CHECK(game.result == Won);
		}
}

static void cargo()
{
	// Domino tilings of a square board, a count known from elsewhere.
	for (int side : { 4, 6 })
		for (bool smallest : { true, false }) {
			ExactCover table(side * side);
			table.smallest = smallest;
			int row = 0;
			for (int c = 0; c < side * side; c++) {
				if (c % side + 1 < side) table.add(row++, { c, c + 1 });
				if (c / side + 1 < side) table.add(row++, { c, c + side });
			}
			CHECK(table.solve(1000000, 100000000) == (side == 4 ? 36 : 6728));
			// The table is put back as it was.
			CHECK(table.solve(1000000, 100000000) == (side == 4 ? 36 : 6728));
		}
	// Loading each crate where the solver says fills the truck.
	for (int size : { 8, 16, 24 })
		for (uint32_t seed = 1; seed <= 10; seed++) {
			Cargo game(size, seed);
			CHECK(game.finishable);
			for (int i = 0; i < int(game.crates.size()) && game.result == Playing; i++) {
				CHECK(game.finishable && game.plan[game.held] >= 0);
				game.crates[game.held].shape = game.planShape[game.held];
				game.cx0 = game.grid.x(game.plan[game.held]);
				game.cy0 = game.grid.y(game.plan[game.held]);
				game.act();
			}
			CHECK(game.result == Won);
		}
	// A crate set down on another takes that one up.
	Cargo game(16, 2);
	game.act();
	int first = 0;
	while (game.crates[first].at < 0) first++;
	game.held = (first + 1) % int(game.crates.size());
	game.cx0 = game.grid.x(game.crates[first].at) + game.crates[first].shape[0].first;
	game.cy0 = game.grid.y(game.crates[first].at) + game.crates[first].shape[0].second;
	game.crates[game.held].shape = { { 0, 0 } };
	game.act();
	CHECK(game.held == first && game.crates[first].at < 0);
}

// The mean fitness of the last five of twenty waves.
static float raids(uint32_t seed, bool evolving)
{
	Infestation game(16, seed);
	if (!evolving) game.mode();
	float late = 0;
	for (int w = 0; w < 20; w++) {
		for (Pest &p : game.pests) {
			p.cell = game.grid.cell(game.rng.below(16), 15);
			while (!p.done) game.step(p);
		}
		game.food = 1000000;
		game.wave = 1;
		game.finishWave();
		if (w >= 15) late += game.lastFitness() / 5;
	}
	return late;
}

static void infestation()
{
	float bred = 0, drawn = 0;
	for (uint32_t seed = 1; seed <= 5; seed++) {
		bred += raids(seed, true) / 5;
		drawn += raids(seed, false) / 5;
	}
	CHECK(bred > drawn + 0.3f);
}

static void towline()
{
	// Every yard can be delivered by the careful route.
	for (int size : { 16, 32, 64 })
		for (uint32_t seed = 1; seed <= 10; seed++) {
			TowLine game(size, seed);
			std::vector<int> route = game.safeRoute();
			size_t next = 0;
			for (int t = 0; game.result == Playing && t < 4000; t++) {
				Dir key = NoDir;
				if (t % TowLine::Frames == 0 && next < route.size()) {
					for (int d = 0; d < 4; d++)
						if (game.grid.step(game.player, Dir(d)) == route[next]) key = Dir(d);
					next++;
				}
				game.tick(key);
			}
			CHECK(game.result == Won);
		}
	// However it is driven, the rope keeps its length and stays out of the posts.
	Rng rng(71);
	for (uint32_t seed = 1; seed <= 10; seed++) {
		TowLine game(16, seed);
		std::fill(game.water.begin(), game.water.end(), uint8_t(0));
		Dir key = North;
		double longest = 0, nearest = 1;
		for (int t = 0; t < 1200 && game.result == Playing; t++) {
			if (rng.below(12) == 0) key = Dir(rng.below(4));
			game.tick(key);
			longest = std::max(longest, game.rope.length());
			for (size_t i = 1; i < game.rope.beads.size(); i++)
				for (int c = 0; c < game.grid.size(); c++)
					if (game.post[c])
						nearest = std::min(nearest, std::hypot(game.rope.beads[i].x - game.grid.x(c), game.rope.beads[i].y - game.grid.y(c)));
		}
		CHECK(longest < 1.1 * Rope::Links * Rope::Link);
		CHECK(nearest > 0.4);
	}
}

// Whether the builder can win, by looking at every game that can follow.
static bool canWin(const std::vector<Pen4> &pens, std::map<std::vector<int>, bool> &memo)
{
	std::vector<int> key;
	for (const Pen4 &p : pens) key.push_back(p.w * 100 + p.h);
	std::sort(key.begin(), key.end());
	auto found = memo.find(key);
	if (found != memo.end()) return found->second;
	bool win = false;
	for (const PenCut &c : cutsOf(pens)) {
		std::vector<Pen4> next = pens;
		split(next, c);
		if (!canWin(next, memo)) {
			win = true;
			break;
		}
	}
	return memo[key] = win;
}

static void shares()
{
	Grundy g(9, 9);
	std::map<std::vector<int>, bool> memo;
	// One pen: the number is nothing exactly when the builder cannot win.
	for (int w = 1; w <= 6; w++)
		for (int h = 1; h <= 5; h++)
			CHECK(canWin({ Pen4{ 0, 0, w, h } }, memo) == (g.of(w, h) != 0));
	// Several pens: the same for the exclusive or of their numbers.
	Rng rng(5);
	for (int t = 0; t < 300; t++) {
		std::vector<Pen4> pens;
		int sum = 0;
		for (int i = 0; i < 2 + rng.below(2); i++) {
			pens.push_back({ 0, 0, 1 + rng.below(5), 1 + rng.below(4) });
			sum ^= g.of(pens.back().w, pens.back().h);
		}
		CHECK(canWin(pens, memo) == (sum != 0));
	}
	// The first builder wins by following the numbers, and the perfect rival
	// wins against anyone who builds anywhere when the numbers allow it.
	int beaten = 0;
	for (uint32_t seed = 1; seed <= 20; seed++) {
		Shares game(16, seed), loser(16, seed);
		CHECK(game.sum() != 0);
		for (Shares *s : { &game, &loser })
			for (int turns = 0; s->result == Playing && turns < 300; turns++) {
				PenCut c;
				if (s == &loser || !s->winningCut(c)) c = cutsOf(s->pens)[rng.below(int(cutsOf(s->pens).size()))];
				const Pen4 &p = s->pens[c.pen];
				s->player = s->grid.cell(p.x + (c.vertical ? c.at - 1 : 0), p.y + (c.vertical ? 0 : c.at - 1));
				s->vertical = c.vertical;
				s->act();
			}
		CHECK(game.result == Won);
		beaten += loser.result == Lost;
	}
	CHECK(beaten >= 15);
}

static void draught()
{
	// A sample of the listed houses: each is still worth playing.
	for (int size : { 16, 24 })
		for (uint32_t i = 0; i < (size == 16 ? 8u : 2u); i++) {
			Draught game(size, i);
			CHECK(game.worthy(Houses[size > 16][i]));
			std::vector<uint8_t> none(game.openings.size(), 0), all(game.openings.size(), 1);
			// Doing nothing loses, so does shutting or opening everything or
			// working any one door or window, and the plan wins.
			CHECK(!game.survives(0, game.initial()));
			CHECK(!game.survives(0, none));
			CHECK(!game.survives(0, all));
			for (int k = 0; k < int(game.openings.size()); k++) {
				std::vector<uint8_t> one = game.initial();
				one[k] ^= 1;
				CHECK(!game.survives(0, one));
			}
			CHECK(game.survives(Draught::Grace, game.plan));
			// Air is neither made nor lost, smoke stays between none and full,
			// and every bit of it is in the house or has left by a window.
			for (int k = 0; k < int(game.openings.size()); k++) game.set(k, game.plan[k]);
			double made = 0, inside = 0;
			for (int t = 0; t < 200; t++) {
				game.air.step();
				made += game.air.heat;
				CHECK(game.air.error() < 2e-3);
			}
			for (double s : game.air.smoke) {
				CHECK(s >= 0 && s <= 1);
				inside += s;
			}
			CHECK(std::fabs(inside + game.air.escaped - made) < 0.02 * made);
		}
	// Walking round the house and working the doors wins too.
	for (uint32_t seed = 1; seed <= 12; seed++) {
		Draught game(16, seed);
		CHECK(game.worthy(Houses[0][seed]));
		Grid open(16, 16);   // the walls, with every door as a way through
		for (int c = 0; c < game.grid.size(); c++)
			for (int d = 0; d < 4; d++) {
				int i = game.openingAt(c, Dir(d));
				if (game.grid.blocked(c, Dir(d)) && (i < 0 || game.openings[i].window)) open.setWall(c, Dir(d), true);
			}
		for (int i = 0; i < int(game.openings.size()) && game.result == Playing; i++) {
			if (game.openings[i].open == bool(game.plan[i])) continue;
			std::vector<int> field = distances(open, game.openings[i].cell);
			while (game.result == Playing && game.player != game.openings[i].cell)
				game.tick(downhill(open, field, game.player));
			// Which way to face, to have this one and no other.
			Dir side = game.openings[i].side;
			if (game.openingAt(game.player, side) != i) continue;
			if (game.openings[i].window || !game.openings[i].open) {
				game.tick(side);   // walking at it: through, if it is a door
				if (!game.openings[i].window) game.tick(opposite(side));
				if (!game.openings[i].window) game.tick(NoDir);
			}
			if (game.openings[i].window) game.act();
			else {
				game.tick(side);
				game.act();
			}
			CHECK(game.openings[i].open == bool(game.plan[i]));
		}
		while (game.result == Playing) game.tick(NoDir);
		CHECK(game.result == Won);
	}
}

static void paperRound()
{
	// On rounds small enough to try every order, annealing finds the cheapest.
	Rng rng(9);
	for (int trial = 0; trial < 10; trial++) {
		PaperRound game(16, trial + 1);
		Errands small = game.errands;
		small.n = 8;
		small.dist.clear();
		small.due.resize(8);
		for (int a = 0; a < 8; a++)
			for (int b = 0; b < 8; b++) small.dist.push_back(game.errands.between(a, b));
		std::vector<int> order = { 1, 2, 3, 4, 5, 6, 7 };
		long least = 1L << 60;
		do least = std::min(least, small.cost(order));
		while (std::next_permutation(order.begin(), order.end()));
		Annealer anneal(small, 60, 0.9995);
		for (int i = 0; i < 20000; i++) anneal.step(rng);
		CHECK(anneal.bestCost == least);
		CHECK(anneal.bestCost == small.cost(anneal.best));
	}
	// Walking the rival's order costs what it says, and wins.
	for (int size : { 8, 16, 64 })
		for (uint32_t seed = 1; seed <= 5; seed++) {
			PaperRound game(size, seed);
			std::vector<int> stops = game.route;
			stops.push_back(0);
			for (int stop : stops) {
				std::vector<int> field = distances(game.grid, game.house[stop]);
				while (game.result == Playing && game.player != game.house[stop])
					game.tick(downhill(game.grid, field, game.player));
			}
			// A house walked past on the way is delivered early, which can only help.
			CHECK(game.result == Won && game.spent() <= game.par);
		}
}

static void games()
{
	Rng keys(13);
	Frame frame;
	for (const char *name : { "traffic", "bonk", "sheepdog", "turfwar", "deadcalm", "lockdown", "nightwatch", "gasleak", "blackice", "loadingbay",
	                          "tugofwar", "smugglers", "searchlights", "cargo", "infestation", "towline",
	                          "shares", "draught", "round" }) {
		for (int size : { 8, 16, 64, 256 }) {
			std::unique_ptr<Game> game = makeGame(name, size, 1);
			if (std::string(name) == "turfwar") static_cast<TurfWar *>(game.get())->iterations = 100;
			int ticks = size == 256 ? 12 : 300;
			for (int i = 0; i < ticks; i++) {
				if (i == ticks / 3) game->mode();
				game->overlay = i > ticks / 2;
				game->tick(Dir(keys.below(5) - 1));
				if (keys.below(10) == 0) game->act();
				if (keys.below(10) == 0) game->rotate();
				if (i % 4 == 0 || size < 64) game->frame(frame);
			}
			CHECK(frame.walls.size() == size_t(game->grid.size()));
			CHECK(game->focus >= 0 && game->focus < game->grid.size());
		}
	}
	// The border is visible, so walking into it is free.
	Bonk bonk(16, 2);
	int noses = bonk.noses;
	bonk.tick(West);
	bonk.tick(South);
	CHECK(bonk.noses == noses && bonk.player == 0);

	// Two cars that meet become a wreck.
	Traffic jam(16, 2);
	Grid open(16, 16);
	jam.grid = open;
	jam.player = open.cell(8, 0);
	// Each car can only step towards the cell between them.
	for (Dir d : { North, South, West }) jam.grid.setWall(open.cell(7, 5), d, true);
	for (Dir d : { North, South, East }) jam.grid.setWall(open.cell(9, 5), d, true);
	jam.cars = { open.cell(7, 5), open.cell(9, 5) };
	for (int i = 0; i < 40 && jam.result == Playing; i++) jam.tick(NoDir);
	CHECK(jam.result == Won && jam.wrecks.size() == 1);
}

int main()
{
	grid();
	paths();
	mazes();
	flocking();
	searching();
	deadcalm();
	lockdown();
	nightwatch();
	gasleak();
	blackice();
	loadingbay();
	tugofwar();
	smugglers();
	searchlights();
	cargo();
	infestation();
	towline();
	shares();
	draught();
	paperRound();
	games();
	std::printf(failures ? "%d failures\n" : "all tests passed\n", failures);
	return failures != 0;
}
