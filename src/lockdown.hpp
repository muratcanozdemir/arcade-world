// Lockdown: seal a vault with few barricades. The fewest that will do it is a
// minimum cut, found as a maximum flow by Dinic's algorithm.
#pragma once
#include "game.hpp"
#include "maze.hpp"
#include "path.hpp"

namespace arcade {

// ANCHOR: dinic
// Maximum flow. Each phase labels the nodes by distance from the source, then
// pushes flow along paths that only go one label further.
class Dinic {
public:
	struct Edge {
		int to, back, left;   // `back` is the index of the reverse edge at `to`
	};
	std::vector<std::vector<Edge> > edges;

	explicit Dinic(int nodes) : edges(nodes) {}

	void add(int a, int b, int capacity)
	{
		edges[a].push_back(Edge{ b, int(edges[b].size()), capacity });
		edges[b].push_back(Edge{ a, int(edges[a].size()) - 1, 0 });
	}

	int run(int source, int sink)
	{
		int flow = 0;
		while (label(source, sink)) {
			next.assign(edges.size(), 0);
			while (augment(source, sink)) flow++;
		}
		return flow;
	}

	// After run: can the source still reach the node?
	bool reaches(int node) const { return level[node] >= 0; }

private:
	std::vector<int> level, next, queue;

	bool label(int source, int sink)
	{
		level.assign(edges.size(), -1);
		level[source] = 0;
		queue.assign(1, source);
		for (size_t head = 0; head < queue.size(); head++) {
			int a = queue[head];
			for (const Edge &e : edges[a])
				if (e.left && level[e.to] < 0) {
					level[e.to] = level[a] + 1;
					queue.push_back(e.to);
				}
		}
		return level[sink] >= 0;
	}

	// One unit along one path. No recursion: a path can cross the whole world.
	bool augment(int source, int sink)
	{
		std::vector<int> path(1, source);
		while (!path.empty()) {
			int a = path.back();
			if (a == sink) {
				for (size_t i = 0; i + 1 < path.size(); i++) {
					Edge &e = edges[path[i]][next[path[i]]];
					e.left--;
					edges[e.to][e.back].left++;
				}
				return true;
			}
			bool deeper = false;
			for (int &i = next[a]; i < int(edges[a].size()); i++) {
				const Edge &e = edges[a][i];
				if (e.left && level[e.to] == level[a] + 1) {
					path.push_back(e.to);
					deeper = true;
					break;
				}
			}
			if (!deeper) {
				level[a] = -1;   // a dead end for the rest of this phase
				path.pop_back();
				if (!path.empty()) next[path.back()]++;
			}
		}
		return false;
	}
};
// ANCHOR_END: dinic

// ANCHOR: cut
// The fewest cells whose removal parts the crew from the vault. A barricade
// takes a cell, not a passage, so each cell is split into a way in and a way
// out, joined by an edge of capacity one.
struct Cut {
	std::vector<int> cells;                   // where to build
	std::vector<std::pair<int, int> > flow;   // passages that carry flow

	Cut(const Grid &g, const std::vector<uint8_t> &vault, const std::vector<int> &crew)
	{
		const int Many = 1 << 20;
		int source = 2 * g.size(), sink = source + 1;
		std::vector<uint8_t> guarded = vault;
		for (int c : crew) guarded[c] = 1;   // nobody builds on top of the crew
		Dinic net(sink + 1);
		for (int c = 0; c < g.size(); c++) {
			net.add(2 * c, 2 * c + 1, guarded[c] ? Many : 1);
			for (int d = 0; d < 4; d++) {
				int n = g.step(c, Dir(d));
				if (n >= 0) net.add(2 * c + 1, 2 * n, Many);
			}
			if (vault[c]) net.add(source, 2 * c, Many);
		}
		for (int c : crew) net.add(2 * c + 1, sink, Many);
		net.run(source, sink);
		for (int c = 0; c < g.size(); c++) {
			// The edge across the cell is full, and only its way in is reachable.
			if (net.reaches(2 * c) && !net.reaches(2 * c + 1)) cells.push_back(c);
			for (const Dinic::Edge &e : net.edges[2 * c + 1])
				if (e.to < source && e.to != 2 * c && Many > e.left && e.left > 0)
					flow.push_back(std::make_pair(c, e.to / 2));
		}
	}
};
// ANCHOR_END: cut

class Lockdown : public Game {
public:
	int player, spare, turns;
	std::vector<uint8_t> vault, barricade;
	std::vector<int> crew, best;
	std::vector<std::pair<int, int> > flow;

	Lockdown(int size, uint32_t seed) : Game(size, size, seed), vault(grid.size(), 0), barricade(grid.size(), 0)
	{
		build();
		Cut cut(grid, vault, crew);
		best = cut.cells;
		flow = cut.flow;
		spare = int(best.size()) + 1;
		turns = tour() * 3 / 2 + grid.width();
		focus = player;
		describe();
	}

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir || grid.step(player, key) < 0) return;
		player = grid.step(player, key);
		focus = player;
		pass();
	}

	void act() override
	{
		if (result != Playing) return;
		if (barricade[player]) {
			barricade[player] = 0;
			spare++;
		} else if (spare && !vault[player] && std::find(crew.begin(), crew.end(), player) == crew.end()) {
			barricade[player] = 1;
			spare--;
		} else {
			return;
		}
		pass();
	}

	// Can any of the crew still walk to the vault?
	bool open() const
	{
		std::vector<uint8_t> seen(grid.size(), 0);
		std::vector<int> queue = crew;
		for (int c : queue) seen[c] = 1;
		for (size_t head = 0; head < queue.size(); head++) {
			int c = queue[head];
			if (vault[c]) return true;
			for (int d = 0; d < 4; d++) {
				int n = grid.step(c, Dir(d));
				if (n >= 0 && !seen[n] && !barricade[n]) {
					seen[n] = 1;
					queue.push_back(n);
				}
			}
		}
		return false;
	}

protected:
	void draw(Frame &f) override
	{
		for (int c = 0; c < grid.size(); c++)
			f.floor[c] = barricade[c] ? Barricade : vault[c] ? Vault : Plain;
		if (overlay || result != Playing) {
			for (const auto &e : flow) f.mark(Line, cx(e.first), cy(e.first), cx(e.second), cy(e.second));
			for (int c : best) f.mark(Ring, cx(c), cy(c), 0.45f);
		}
		for (int c : crew) f.sprite(cx(c), cy(c), Red, NoDir);
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	// A maze with some walls knocked out, so that there are loops to cut.
	void build()
	{
		Wilson(grid, rng).run();
		for (int i = 0; i < grid.size() / 10; i++) grid.setWall(rng.below(grid.size()), Dir(rng.below(4)), false);
		int room = std::max(3, grid.width() / 5);
		int left = (grid.width() - room) / 2, bottom = (grid.height() - room) / 2;
		for (int y = bottom; y < bottom + room; y++)
			for (int x = left; x < left + room; x++) {
				int c = grid.cell(x, y);
				vault[c] = 1;
				if (x + 1 < left + room) grid.setWall(c, East, false);
				if (y + 1 < bottom + room) grid.setWall(c, North, false);
			}
		int right = grid.width() - 1, top = grid.height() - 1;
		crew = { grid.cell(0, 0), grid.cell(right, 0), grid.cell(0, top), grid.cell(right, top) };
		player = grid.cell(left, bottom);
	}

	// Steps to visit the cells of the cut, nearest first: a fair time to allow.
	int tour() const
	{
		std::vector<int> left = best;
		int at = player, steps = 0;
		while (!left.empty()) {
			std::vector<int> dist = distances(grid, at);
			auto near = std::min_element(left.begin(), left.end(), [&](int a, int b) { return dist[a] < dist[b]; });
			steps += dist[*near];
			at = *near;
			left.erase(near);
		}
		return steps;
	}

	void pass()
	{
		--turns;
		if (!open()) {
			result = Won;
		} else if (!turns) {
			result = Lost;
		}
		describe();
	}

	void describe()
	{
		status = std::to_string(spare) + " barricades, " + std::to_string(turns) + " turns.";
		if (result == Won) status = "The vault is sealed. The fewest barricades that could: " + std::to_string(best.size()) + ".";
		if (result == Lost) status = "The crew is in. A cut of " + std::to_string(best.size()) + " would have held.";
	}
};

}
