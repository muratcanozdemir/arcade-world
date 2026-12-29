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

static void tours()
{
	Rng rng(5);
	Grid g(64, 64);
	for (int trial = 0; trial < 50; trial++) {
		std::vector<int> stops;
		for (int i = 0; i < 30; i++) stops.push_back(rng.below(g.size()));
		std::vector<int> route = nearestNeighbour(g, 0, stops);
		int length = routeLength(g, 0, route);
		while (twoOptStep(g, 0, route)) {
			CHECK(routeLength(g, 0, route) < length);
			length = routeLength(g, 0, route);
		}
		std::multiset<int> before(stops.begin(), stops.end()), after(route.begin(), route.end());
		CHECK(before == after);
	}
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

static void games()
{
	Rng keys(13);
	Frame frame;
	for (const char *name : { "traffic", "bonk", "sheepdog", "paperwork", "turfwar" }) {
		for (int size : { 8, 16, 64, 256 }) {
			std::unique_ptr<Game> game = makeGame(name, size, 1);
			if (std::string(name) == "turfwar") static_cast<TurfWar *>(game.get())->iterations = 100;
			int ticks = size == 256 ? 12 : 300;
			for (int i = 0; i < ticks; i++) {
				if (i == ticks / 3) game->mode();
				game->overlay = i > ticks / 2;
				game->tick(Dir(keys.below(5) - 1));
				if (i % 4 == 0 || size < 64) game->frame(frame);
			}
			CHECK(frame.walls.size() == size_t(size) * size);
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
	tours();
	searching();
	games();
	std::printf(failures ? "%d failures\n" : "all tests passed\n", failures);
	return failures != 0;
}
