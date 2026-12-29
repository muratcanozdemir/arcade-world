// The five games. No browser code here: the page calls tick() and draws a Frame.
#pragma once
#include <memory>
#include <string>
#include "boids.hpp"
#include "maze.hpp"
#include "mcts.hpp"
#include "path.hpp"
#include "tour.hpp"

namespace arcade {

enum Result { Playing = 0, Won = 1, Lost = 2 };
enum Colour { Yellow, Red, Blue, Green, Grey, White };
enum Mark { Tint, Dot, Line, Ring, Text };

struct Frame {
	std::vector<uint8_t> floor;   // 0 plain, 1 pen, 2 your fence, 3 rival fence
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

// ---------------------------------------------------------------- Traffic Jam
class Traffic : public Game {
public:
	int player;
	std::vector<int> cars, wrecks;
	bool flow = false;

	Traffic(int size, uint32_t seed) : Game(size, size, seed)
	{
		scatter(grid.size() / 24);
		player = grid.cell(grid.width() / 2, grid.height() / 2);
		std::vector<int> dist = distances(grid, player);
		std::vector<uint8_t> taken(grid.size(), 0);
		int want = std::max(3, std::min(60, grid.size() / 40));
		for (int tries = 0; int(cars.size()) < want && tries < grid.size() * 8; tries++) {
			int c = rng.below(grid.size());
			if (!taken[c] && dist[c] > grid.width() / 3) {
				taken[c] = 1;
				cars.push_back(c);
			}
		}
		focus = player;
		describe(0);
	}

	void mode() override { flow = !flow; describe(0); }

	// ANCHOR: traffic
	void tick(Dir key) override
	{
		if (result != Playing) return;
		if (key != NoDir && grid.step(player, key) >= 0) player = grid.step(player, key);
		focus = player;
		if (caught()) return;
		if (++ticks % 2) return;   // the traffic moves at half your speed

		long settled = 0;
		std::vector<int> field;
		if (flow) {
			field = distances(grid, player);
			for (int d : field) settled += d >= 0;
		}
		for (int &car : cars) {
			Dir d;
			if (flow) {
				d = downhill(grid, field, car);
			} else {
				d = astar.search(grid, car, player);
				settled += long(astar.expanded.size());
			}
			if (d != NoDir) car = grid.step(car, d);
		}
		crash();
		describe(settled);
		if (caught()) return;
		if (cars.empty()) result = Won;
	}
	// ANCHOR_END: traffic

protected:
	void draw(Frame &f) override
	{
		if (overlay && !cars.empty()) {
			if (flow) {
				std::vector<int> field = distances(grid, player);
				for (int c = 0; c < grid.size(); c++)
					if (field[c] >= 0) f.mark(Tint, cx(c), cy(c), 0.5f - 0.45f * std::min(1.0f, field[c] / float(grid.width())));
			} else {
				int nearest = cars[0];
				for (int c : cars)
					if (grid.manhattan(c, player) < grid.manhattan(nearest, player)) nearest = c;
				astar.search(grid, nearest, player);
				for (int c : astar.expanded) f.mark(Tint, cx(c), cy(c), 0.3f);
				f.mark(Ring, cx(nearest), cy(nearest), 0.7f);
			}
		}
		for (int c : wrecks) f.sprite(cx(c), cy(c), Grey, NoDir);
		for (int c : cars) f.sprite(cx(c), cy(c), Red, NoDir);
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	AStar astar;
	long ticks = 0;

	bool caught()
	{
		if (std::find(cars.begin(), cars.end(), player) == cars.end() &&
		    std::find(wrecks.begin(), wrecks.end(), player) == wrecks.end())
			return false;
		result = Lost;
		return true;
	}

	// ANCHOR: crash
	// Two cars in one cell, or a car on a wreck, makes a wreck there.
	void crash()
	{
		std::vector<int> count(grid.size(), 0);
		for (int c : wrecks) count[c] = 2;
		for (int c : cars) count[c]++;
		std::vector<int> still;
		for (int c : cars) {
			if (count[c] < 2)
				still.push_back(c);
			else if (std::find(wrecks.begin(), wrecks.end(), c) == wrecks.end())
				wrecks.push_back(c);
		}
		cars.swap(still);
	}
	// ANCHOR_END: crash

	void describe(long settled)
	{
		status = std::to_string(cars.size()) + " cars left. " + (flow ? "Flow field" : "A* per car") +
		         ": " + std::to_string(settled) + " cells settled.";
	}
};

// ---------------------------------------------------------------------- Bonk
class Bonk : public Game {
public:
	int player = 0, flag = 0, noses;
	std::vector<uint8_t> known;

	Bonk(int size, uint32_t seed) : Game(size, size, seed), known(grid.size(), 0)
	{
		Wilson(grid, rng).run();
		std::vector<int> dist = distances(grid, player);
		for (int c = 0; c < grid.size(); c++)
			if (dist[c] > dist[flag]) flag = c;
		noses = grid.size() * 6 / 10;
		// The border is in sight from the start, so bumping it costs nothing.
		Grid open(grid.width(), grid.height());
		for (int c = 0; c < grid.size(); c++) known[c] = open.mask(c);
		describe();
	}

	// ANCHOR: bonk
	void tick(Dir key) override
	{
		if (overlay) {
			replay();
			return;
		}
		if (result != Playing || key == NoDir) return;
		int n = grid.step(player, key);
		if (n >= 0) {
			player = n;
		} else if (!(known[player] >> key & 1)) {   // a wall you know costs nothing
			known[player] |= 1 << key;
			// Not the border, so there is a cell on the other side.
			int x = grid.x(player) + (key == East) - (key == West);
			int y = grid.y(player) + (key == North) - (key == South);
			known[grid.cell(x, y)] |= 1 << opposite(key);
			if (--noses == 0) result = Lost;
		}
		focus = player;
		if (player == flag) result = Won;
		describe();
	}
	// ANCHOR_END: bonk

protected:
	void draw(Frame &f) override
	{
		if (overlay && demo) {
			for (int c = 0; c < grid.size(); c++) {
				f.walls[c] = demo->grid.mask(c);
				if (demo->wilson.inMaze[c]) f.mark(Tint, cx(c), cy(c), 0.3f);
			}
			const Wilson &w = demo->wilson;
			if (!w.done()) {
				std::vector<uint8_t> drawn(grid.size(), 0);
				for (int c = w.from; c != w.at && !drawn[c];) {
					drawn[c] = 1;
					Dir d = w.exit[c];
					int n = demo->grid.cell(grid.x(c) + (d == East) - (d == West), grid.y(c) + (d == North) - (d == South));
					f.mark(Line, cx(c), cy(c), cx(n), cy(n));
					c = n;
				}
				f.mark(Ring, cx(w.at), cy(w.at), 0.6f);
			}
			return;
		}
		f.walls = known;
		f.sprite(cx(flag), cy(flag), Green, NoDir);
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	// A second maze, built in front of you while the overlay is on.
	struct Demo {
		Grid grid;
		Rng rng;
		Wilson wilson;
		Demo(int w, int h, uint32_t seed) : grid(w, h), rng(seed), wilson(grid, rng) {}
	};
	std::unique_ptr<Demo> demo;

	void replay()
	{
		if (!demo) demo.reset(new Demo(grid.width(), grid.height(), rng.next()));
		for (int i = 0; i < 1 + grid.size() / 64; i++) demo->wilson.step();
		status = demo->wilson.done() ? "Maze finished. Turn the overlay off to play." : "Wilson's algorithm at work.";
	}

	void describe()
	{
		status = result == Won ? "You found the flag." : std::to_string(noses) + " bumps left.";
	}
};

// ------------------------------------------------------------------ Sheepdog
class Sheepdog : public Game {
public:
	int dog, penSide, penned = 0, total;
	Flock flock;

	Sheepdog(int size, uint32_t seed) : Game(size, size, seed)
	{
		dog = grid.cell(1, 1);
		penSide = std::max(5, grid.width() / 4);
		total = std::max(6, std::min(600, grid.size() / 20));
		while (int(flock.boids.size()) < total) {
			float x = float(rng.below(grid.width() * 10)) / 10, y = float(rng.below(grid.height() * 10)) / 10;
			x = std::min(x, grid.width() - 1.0f);
			y = std::min(y, grid.height() - 1.0f);
			if (!inPen(x, y)) flock.boids.push_back(Boid{ x, y, 0, 0 });
		}
		focus = dog;
		describe();
	}

	bool inPen(float x, float y) const { return x >= grid.width() - penSide && y >= grid.height() - penSide; }
	void mode() override { flock.brute = !flock.brute; describe(); }

	void tick(Dir key) override
	{
		if (result != Playing) return;
		if (key != NoDir && grid.step(dog, key) >= 0) dog = grid.step(dog, key);
		focus = dog;
		flock.step(float(grid.width()), float(grid.height()), cx(dog), cy(dog));
		std::vector<Boid> loose;
		for (const Boid &b : flock.boids) {
			if (inPen(b.x, b.y)) penned++;
			else loose.push_back(b);
		}
		flock.boids.swap(loose);
		if (flock.boids.empty()) result = Won;
		describe();
	}

protected:
	void draw(Frame &f) override
	{
		for (int c = 0; c < grid.size(); c++)
			if (inPen(cx(c), cy(c))) f.floor[c] = 1;
		if (overlay) {
			const SpatialHash &h = flock.hash;
			for (int b = 0; b < int(h.head.size()); b++) {
				if (h.head[b] < 0) continue;
				float x = (b % h.cols) * h.side - 0.5f, y = (b / h.cols) * h.side - 0.5f;
				f.mark(Line, x, y, x + h.side, y);
				f.mark(Line, x, y, x, y + h.side);
				f.mark(Line, x + h.side, y, x + h.side, y + h.side);
				f.mark(Line, x, y + h.side, x + h.side, y + h.side);
			}
			f.mark(Ring, cx(dog), cy(dog), Flock::Fear);
		}
		for (const Boid &b : flock.boids) f.sprite(b.x, b.y, White, NoDir);
		f.sprite(cx(dog), cy(dog), Yellow, NoDir);
	}

private:
	void describe()
	{
		status = std::to_string(penned) + " of " + std::to_string(total) + " penned. " +
		         (flock.brute ? "Brute force" : "Spatial hash") + ": " + std::to_string(flock.pairs) + " pairs checked.";
	}
};

// ----------------------------------------------------------------- Paperwork
class Paperwork : public Game {
public:
	int you, rival;
	std::vector<int> yours, route;   // desks you still owe, and the rival's plan

	Paperwork(int size, uint32_t seed) : Game(size, size, seed)
	{
		you = rival = grid.cell(grid.width() / 2, grid.height() / 2);
		int want = std::max(6, std::min(40, grid.width()));
		while (int(yours.size()) < want) {
			int c = rng.below(grid.size());
			if (c != you && std::find(yours.begin(), yours.end(), c) == yours.end()) yours.push_back(c);
		}
		route = nearestNeighbour(grid, rival, yours);
		focus = you;
		describe();
	}

	void tick(Dir key) override
	{
		if (result != Playing) return;
		if (key != NoDir && grid.step(you, key) >= 0) you = grid.step(you, key);
		focus = you;
		yours.erase(std::remove(yours.begin(), yours.end(), you), yours.end());
		if (yours.empty()) {
			result = Won;
		} else if (++ticks % 12) {   // the rival rests one tick in twelve
			twoOptStep(grid, rival, route);
			int to = route.front();
			Dir d = grid.x(to) != grid.x(rival) ? (grid.x(to) > grid.x(rival) ? East : West)
			                                    : (grid.y(to) > grid.y(rival) ? North : South);
			rival = grid.step(rival, d);
			if (rival == to) route.erase(route.begin());
			if (route.empty()) result = Lost;
		}
		describe();
	}

protected:
	void draw(Frame &f) override
	{
		if (overlay) {
			int at = rival;
			for (int c : route) {
				f.mark(Line, cx(at), cy(at), cx(c), cy(c));
				at = c;
			}
		}
		for (int c : route) f.mark(Ring, cx(c), cy(c), 0.45f);
		for (int c : yours) f.mark(Dot, cx(c), cy(c), 0.25f);
		f.sprite(cx(rival), cy(rival), Blue, NoDir);
		f.sprite(cx(you), cy(you), Yellow, NoDir);
	}

private:
	long ticks = 0;
	void describe()
	{
		status = "You: " + std::to_string(yours.size()) + " desks left. Rival: " + std::to_string(route.size()) +
		         ", by a route " + std::to_string(routeLength(grid, rival, route)) + " steps long.";
	}
};

// ------------------------------------------------------------------ Turf War
class TurfWar : public Game {
public:
	Turf turf;
	Mcts search;
	int iterations = 1500;
	int asked = -1;   // where the rival stood when it last searched

	TurfWar(int size, uint32_t seed) : Game(size, size, seed), turf(size, size)
	{
		grid = turf.grid;
		focus = turf.pos[0];
		status = "One arrow, one move. Do not get boxed in.";
	}

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir || turf.target(key) < 0) return;
		turf.play(key);
		focus = turf.pos[0];
		Dir options[4];
		if (!turf.moves(options)) {
			result = Won;
			status = "The rival is boxed in.";
			return;
		}
		asked = turf.pos[1];
		turf.play(search.choose(turf, iterations, rng));
		if (!turf.moves(options)) {
			result = Lost;
			status = "You are boxed in.";
			return;
		}
		status = std::to_string(iterations) + " playouts for the last reply.";
	}

protected:
	void draw(Frame &f) override
	{
		for (int c = 0; c < grid.size(); c++)
			if (turf.owner[c]) f.floor[c] = uint8_t(turf.owner[c] + 1);
		if (overlay && asked >= 0) {
			for (int d = 0; d < 4; d++) {
				int n = turf.grid.step(asked, Dir(d));
				if (n >= 0 && search.visits[d]) f.mark(Text, cx(n), cy(n), float(search.visits[d]));
			}
		}
		f.sprite(cx(turf.pos[1]), cy(turf.pos[1]), Red, NoDir);
		f.sprite(cx(turf.pos[0]), cy(turf.pos[0]), Yellow, NoDir);
	}
};

inline std::unique_ptr<Game> makeGame(const std::string &name, int size, uint32_t seed)
{
	if (name == "bonk") return std::unique_ptr<Game>(new Bonk(size, seed));
	if (name == "sheepdog") return std::unique_ptr<Game>(new Sheepdog(size, seed));
	if (name == "paperwork") return std::unique_ptr<Game>(new Paperwork(size, seed));
	if (name == "turfwar") return std::unique_ptr<Game>(new TurfWar(size, seed));
	return std::unique_ptr<Game>(new Traffic(size, seed));
}

}
