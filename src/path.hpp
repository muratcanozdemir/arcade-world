// Shortest paths on a grid: a breadth-first flow field, and A*.
#pragma once
#include <functional>
#include <queue>
#include <utility>
#include "grid.hpp"

namespace arcade {

// ANCHOR: flow
// Steps from every cell to the target (-1 where there is no way). One search
// serves any number of chasers: each steps to a neighbour one closer.
inline std::vector<int> distances(const Grid &g, int target)
{
	std::vector<int> dist(g.size(), -1);
	std::vector<int> queue(1, target);
	dist[target] = 0;
	for (size_t head = 0; head < queue.size(); head++) {
		int c = queue[head];
		for (int d = 0; d < 4; d++) {
			int n = g.step(c, Dir(d));
			if (n >= 0 && dist[n] < 0) {
				dist[n] = dist[c] + 1;
				queue.push_back(n);
			}
		}
	}
	return dist;
}

inline Dir downhill(const Grid &g, const std::vector<int> &dist, int c)
{
	for (int d = 0; d < 4; d++) {
		int n = g.step(c, Dir(d));
		if (n >= 0 && dist[n] >= 0 && dist[n] < dist[c]) return Dir(d);
	}
	return NoDir;
}
// ANCHOR_END: flow

// ANCHOR: astar
class AStar {
public:
	std::vector<int> expanded;   // cells settled by the last search

	// First direction of a shortest path, or NoDir.
	Dir search(const Grid &g, int start, int goal)
	{
		prepare(g.size());
		expanded.clear();
		// (f, -cost so far): among equal estimates, go deeper first.
		typedef std::pair<std::pair<int, int>, int> Entry;
		std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry> > open;
		open.push(Entry(std::make_pair(g.manhattan(start, goal), 0), start));
		visit(start, 0, NoDir);
		while (!open.empty()) {
			int c = open.top().second;
			int reached = -open.top().first.second;
			open.pop();
			if (reached > cost[c]) continue;   // an older, longer way here
			expanded.push_back(c);
			if (c == goal) return first[c];
			for (int d = 0; d < 4; d++) {
				int n = g.step(c, Dir(d));
				if (n < 0 || (stamp[n] == now && cost[n] <= reached + 1)) continue;
				visit(n, reached + 1, c == start ? Dir(d) : first[c]);
				open.push(Entry(std::make_pair(reached + 1 + g.manhattan(n, goal), -(reached + 1)), n));
			}
		}
		return NoDir;
	}

	int length(int goal) const { return goal < int(stamp.size()) && stamp[goal] == now ? cost[goal] : -1; }

private:
	std::vector<int> cost;
	std::vector<Dir> first;
	std::vector<unsigned> stamp;
	unsigned now = 0;

	// The arrays are kept between searches. A new stamp empties them at no cost.
	void prepare(int cells)
	{
		if (int(stamp.size()) != cells) {
			cost.assign(cells, 0);
			first.assign(cells, NoDir);
			stamp.assign(cells, 0);
			now = 0;
		}
		now++;
	}

	void visit(int c, int g, Dir d)
	{
		stamp[c] = now;
		cost[c] = g;
		first[c] = d;
	}
};
// ANCHOR_END: astar

}
