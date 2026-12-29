// Visiting every point by a short route: nearest neighbour, then 2-opt.
#pragma once
#include "grid.hpp"

namespace arcade {

// ANCHOR: nearest
// The route starts at a cell and need not return to it.
inline int routeLength(const Grid &g, int start, const std::vector<int> &route)
{
	int length = 0, at = start;
	for (int c : route) {
		length += g.manhattan(at, c);
		at = c;
	}
	return length;
}

inline std::vector<int> nearestNeighbour(const Grid &g, int start, std::vector<int> stops)
{
	std::vector<int> route;
	int at = start;
	while (!stops.empty()) {
		size_t best = 0;
		for (size_t i = 1; i < stops.size(); i++)
			if (g.manhattan(at, stops[i]) < g.manhattan(at, stops[best])) best = i;
		at = stops[best];
		route.push_back(at);
		stops.erase(stops.begin() + best);
	}
	return route;
}
// ANCHOR_END: nearest

// ANCHOR: twoopt
// Reverses one stretch of the route if that shortens it.
inline bool twoOptStep(const Grid &g, int start, std::vector<int> &route)
{
	int n = int(route.size());
	for (int i = 0; i + 1 < n; i++) {
		int before = i ? route[i - 1] : start;
		for (int j = i + 1; j < n; j++) {
			int change = g.manhattan(before, route[j]) - g.manhattan(before, route[i]);
			if (j + 1 < n)
				change += g.manhattan(route[i], route[j + 1]) - g.manhattan(route[j], route[j + 1]);
			if (change < 0) {
				std::reverse(route.begin() + i, route.begin() + j + 1);
				return true;
			}
		}
	}
	return false;
}
// ANCHOR_END: twoopt

}
