// Loading Bay: several robots, one warehouse, no collisions. Conflict-based
// search finds the plan with the least total time.
#pragma once
#include <queue>
#include <set>
#include <tuple>
#include <unordered_map>
#include "game.hpp"
#include "path.hpp"

namespace arcade {

typedef std::vector<int> Route;   // the cell at each time step, from 0

inline int cellAt(const Route &r, int t) { return r[std::min(size_t(t), r.size() - 1)]; }

// ANCHOR: constraints
// What one robot is forbidden: being in a cell at a time, making a move that
// ends at a time, or being in a cell at any time from some moment on.
struct Rules {
	std::set<std::pair<int, int> > cell;          // (cell, time)
	std::set<std::tuple<int, int, int> > move;    // (from, to, time)
	std::unordered_map<int, int> taken;           // cell -> first time it is taken for good

	bool allows(int from, int to, int t) const
	{
		auto parked = taken.find(to);
		return !cell.count({ to, t }) && !move.count({ from, to, t }) && (parked == taken.end() || t < parked->second);
	}
};
// ANCHOR_END: constraints

// ANCHOR: spacetime
// A* over cells and times. A robot may wait. It may stop at its goal only when
// nothing later asks for that cell.
inline Route spaceTime(const Grid &g, int start, int goal, const std::vector<int> &toGoal, const Rules &rules)
{
	int free = 0;   // the first time from which the goal stays clear
	for (const auto &v : rules.cell)
		if (v.first == goal) free = std::max(free, v.second + 1);
	if (toGoal[start] < 0 || rules.taken.count(goal)) return Route();
	int last = 0;
	for (const auto &v : rules.cell) last = std::max(last, v.second);
	for (const auto &v : rules.taken) last = std::max(last, v.second);
	const int horizon = last + g.size();

	const long long n = g.size();
	std::unordered_map<long long, long long> parent;   // state -> the one before
	typedef std::pair<std::pair<int, int>, long long> Entry;   // (estimate, -time), state
	std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry> > open;
	open.push({ { toGoal[start], 0 }, start });
	parent[start] = -1;
	while (!open.empty()) {
		long long state = open.top().second;
		open.pop();
		int c = int(state % n), t = int(state / n);
		if (c == goal && t >= free) {
			Route r;
			for (long long s = state; s >= 0; s = parent[s]) r.push_back(int(s % n));
			std::reverse(r.begin(), r.end());
			return r;
		}
		if (t >= horizon) continue;
		for (int d = -1; d < 4; d++) {
			int to = d < 0 ? c : g.step(c, Dir(d));
			if (to < 0 || !rules.allows(c, to, t + 1)) continue;
			long long next = (t + 1) * n + to;
			if (!parent.emplace(next, state).second) continue;
			open.push({ { t + 1 + toGoal[to], -(t + 1) }, next });
		}
	}
	return Route();
}
// ANCHOR_END: spacetime

struct Fleet {
	std::vector<Route> routes;   // empty if nothing was found
	bool optimal = false;
	int cost = 0, nodes = 0;
	std::vector<int> conflicts;  // cells where the robots' own plans clashed
};

struct Conflict {
	int a = -1, b = -1, time = 0, cell = 0, other = -1;   // `other` is set for a swap
};

inline Conflict firstConflict(const std::vector<Route> &routes)
{
	size_t longest = 0;
	for (const Route &r : routes) longest = std::max(longest, r.size());
	for (int t = 1; t < int(longest); t++)
		for (int a = 0; a < int(routes.size()); a++)
			for (int b = a + 1; b < int(routes.size()); b++) {
				int ca = cellAt(routes[a], t), cb = cellAt(routes[b], t);
				if (ca == cb) return Conflict{ a, b, t, ca, -1 };
				if (ca == cellAt(routes[b], t - 1) && cb == cellAt(routes[a], t - 1)) return Conflict{ a, b, t, cb, ca };
			}
	return Conflict();
}

inline int sumOfCosts(const std::vector<Route> &routes)
{
	int total = 0;
	for (const Route &r : routes) total += int(r.size()) - 1;
	return total;
}

// ANCHOR: cbs
// Plan each robot as if it were alone. Where two plans clash, split: in one
// branch the first robot is barred from that place and time, in the other the
// second is. Always grow the cheapest branch, so the first plan without a clash
// is a cheapest one.
inline Fleet conflictSearch(const Grid &g, const std::vector<int> &starts, const std::vector<int> &goals, int limit)
{
	struct Node {
		std::vector<Rules> rules;
		std::vector<Route> routes;
	};
	Fleet fleet;
	std::vector<std::vector<int> > toGoal;
	Node root;
	root.rules.resize(starts.size());
	for (size_t i = 0; i < starts.size(); i++) {
		toGoal.push_back(distances(g, goals[i]));
		root.routes.push_back(spaceTime(g, starts[i], goals[i], toGoal[i], root.rules[i]));
		if (root.routes[i].empty()) return fleet;
	}
	std::vector<Node> tree(1, root);
	std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int> >, std::greater<std::pair<int, int> > > open;
	open.push({ sumOfCosts(root.routes), 0 });
	while (!open.empty() && fleet.nodes < limit) {
		int at = open.top().second;
		open.pop();
		fleet.nodes++;
		Conflict c = firstConflict(tree[at].routes);
		if (c.a < 0) {
			fleet.routes = tree[at].routes;
			fleet.cost = sumOfCosts(fleet.routes);
			fleet.optimal = true;
			return fleet;
		}
		fleet.conflicts.push_back(c.cell);
		for (int side = 0; side < 2; side++) {
			Node child = tree[at];
			int who = side ? c.b : c.a;
			if (c.other < 0)
				child.rules[who].cell.insert({ c.cell, c.time });
			else
				child.rules[who].move.insert(std::make_tuple(side ? c.other : c.cell, side ? c.cell : c.other, c.time));
			child.routes[who] = spaceTime(g, starts[who], goals[who], toGoal[who], child.rules[who]);
			if (child.routes[who].empty()) continue;
			open.push({ sumOfCosts(child.routes), int(tree.size()) });
			tree.push_back(std::move(child));
		}
	}
	return fleet;
}
// ANCHOR_END: cbs

// ANCHOR: priority
// The quick way: plan the robots one after another, each keeping out of the way
// of those already planned. It may cost more, or find nothing.
inline Fleet prioritised(const Grid &g, const std::vector<int> &starts, const std::vector<int> &goals)
{
	Fleet fleet;
	Rules rules;
	for (size_t i = 0; i < starts.size(); i++) {
		Route r = spaceTime(g, starts[i], goals[i], distances(g, goals[i]), rules);
		if (r.empty()) return Fleet();
		for (int t = 1; t < int(r.size()); t++) {
			rules.cell.insert({ r[t], t });
			rules.move.insert(std::make_tuple(r[t], r[t - 1], t));   // nobody may swap with it
		}
		rules.taken[r.back()] = int(r.size()) - 1;
		fleet.routes.push_back(r);
	}
	// A later robot may not yet have left its start when an earlier one arrives.
	if (firstConflict(fleet.routes).a >= 0) return Fleet();
	fleet.cost = sumOfCosts(fleet.routes);
	return fleet;
}
// ANCHOR_END: priority

class LoadingBay : public Game {
public:
	static constexpr int Limit = 3000;   // branches before the search gives up
	std::vector<int> robots, goals, arrived;
	std::vector<Dir> orders;
	Fleet best, quick;
	bool showQuick = false;
	int turns, taken = 0;

	LoadingBay(int size, uint32_t seed) : Game(size, size, seed)
	{
		shelves();
		int fleet = size < 12 ? 3 : 4;
		// Deal again until the search can prove a best plan.
		for (int attempt = 0; attempt < 20; attempt++) {
			robots.clear();
			goals.clear();
			deal(robots, 0, fleet);
			deal(goals, grid.width() - 3, fleet);
			best = conflictSearch(grid, robots, goals, Limit);
			if (best.optimal) break;
		}
		quick = prioritised(grid, robots, goals);
		if (!best.optimal) best.routes = quick.routes, best.cost = quick.cost;
		size_t longest = 2 * size_t(grid.width());
		for (const Route &r : best.routes) longest = std::max(longest, r.size());
		turns = int(longest) * 2;
		arrived.assign(robots.size(), 0);
		focus = robots[0];
		describe();
	}

	void mode() override
	{
		showQuick = !showQuick;
		describe();
	}

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir || grid.step(robots[orders.size()], key) < 0) return;
		order(key);
	}

	void act() override
	{
		if (result == Playing) order(NoDir);
	}

protected:
	void draw(Frame &f) override
	{
		const Fleet &shown = showQuick ? quick : best;
		if (overlay || result != Playing) {
			for (const Route &r : shown.routes)
				for (size_t t = 1; t < r.size(); t++)
					if (r[t] != r[t - 1]) f.mark(Line, cx(r[t - 1]), cy(r[t - 1]), cx(r[t]), cy(r[t]));
			if (!showQuick)
				for (int c : best.conflicts) f.mark(Ring, cx(c), cy(c), 0.25f);
		}
		for (size_t i = 0; i < goals.size(); i++) {
			f.mark(Ring, cx(goals[i]), cy(goals[i]), 0.45f);
			f.mark(Text, cx(goals[i]), cy(goals[i]), float(i + 1));
		}
		for (size_t i = 0; i < robots.size(); i++) {
			f.sprite(cx(robots[i]), cy(robots[i]), Grey, NoDir);
			f.mark(Text, cx(robots[i]), cy(robots[i]), float(i + 1));
		}
		if (result != Playing) return;
		// The orders already given, and the robot waiting for one.
		for (size_t i = 0; i < orders.size(); i++)
			if (orders[i] != NoDir) {
				int to = grid.step(robots[i], orders[i]);
				f.mark(Line, cx(robots[i]), cy(robots[i]), cx(to), cy(to));
			}
		f.mark(Ring, cx(robots[orders.size()]), cy(robots[orders.size()]), 0.6f);
	}

private:
	// Aisles one cell wide, with a cross-aisle every fourth row.
	void shelves()
	{
		for (int x = 1; x < grid.width() - 2; x++)
			for (int y = 0; y < grid.height(); y++)
				if (y % 4) grid.setWall(grid.cell(x, y), East, true);
	}

	// Cells in the two columns from `left`, all different.
	void deal(std::vector<int> &out, int left, int count)
	{
		while (int(out.size()) < count) {
			int c = grid.cell(left + rng.below(3), rng.below(grid.height()));
			if (std::find(out.begin(), out.end(), c) == out.end()) out.push_back(c);
		}
	}

	// One order per robot; then they all move at once.
	void order(Dir d)
	{
		orders.push_back(d);
		if (orders.size() == robots.size()) {
			move();
			orders.clear();
		}
		focus = robots[orders.size()];
		describe();
	}

	void move()
	{
		std::vector<int> next = robots;
		for (size_t i = 0; i < robots.size(); i++)
			if (orders[i] != NoDir) next[i] = grid.step(robots[i], orders[i]);
		taken++;
		bool clash = false, home = true;
		for (size_t i = 0; i < robots.size(); i++) {
			for (size_t j = i + 1; j < robots.size(); j++)
				clash = clash || next[i] == next[j] || (next[i] == robots[j] && next[j] == robots[i]);
			if (next[i] != robots[i] && next[i] == goals[i]) arrived[i] = taken;
			home = home && next[i] == goals[i];
		}
		robots.swap(next);
		if (clash) result = Lost;
		else if (home) result = Won;
		else if (taken == turns) result = Lost;
	}

	void describe()
	{
		if (result == Won) {
			int total = 0;
			for (int t : arrived) total += t;
			status = "All delivered. Your total time: " + std::to_string(total) + ". The solver's: " +
			         std::to_string(best.cost) + ".";
			return;
		}
		if (result == Lost) {
			status = taken == turns ? "Out of time." : "The robots collided.";
			return;
		}
		status = "Order robot " + std::to_string(orders.size() + 1) + ". " + std::to_string(turns - taken) + " steps left.";
		if (!overlay) return;
		if (showQuick)
			status += quick.routes.empty() ? " One at a time: no plan found."
			                               : " One at a time: total " + std::to_string(quick.cost) + ".";
		else
			status += best.optimal ? " Conflict search: total " + std::to_string(best.cost) + ", " +
			                             std::to_string(best.nodes) + " branches."
			                       : " Conflict search gave up; this plan is one at a time.";
	}
};

}
