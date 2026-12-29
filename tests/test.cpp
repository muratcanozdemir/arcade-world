#include <cstdio>
#include <map>
#include <set>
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

static void games()
{
	Rng keys(13);
	Frame frame;
	for (const char *name : { "traffic", "bonk", "sheepdog", "turfwar", "deadcalm", "lockdown", "nightwatch", "gasleak", "blackice", "loadingbay" }) {
		for (int size : { 8, 16, 64, 256 }) {
			std::unique_ptr<Game> game = makeGame(name, size, 1);
			if (std::string(name) == "turfwar") static_cast<TurfWar *>(game.get())->iterations = 100;
			int ticks = size == 256 ? 12 : 300;
			for (int i = 0; i < ticks; i++) {
				if (i == ticks / 3) game->mode();
				game->overlay = i > ticks / 2;
				game->tick(Dir(keys.below(5) - 1));
				if (keys.below(10) == 0) game->act();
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
	games();
	std::printf(failures ? "%d failures\n" : "all tests passed\n", failures);
	return failures != 0;
}
