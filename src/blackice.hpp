// Black Ice: crossing a yard where steps sometimes slip. The best way over is
// found by value iteration, and learned from experience by Q-learning.
#pragma once
#include <cmath>
#include "game.hpp"
#include "path.hpp"

namespace arcade {

// ANCHOR: yard
// A step goes where it is meant to 8 times in 10, and to one side or the other
// once each. A wall stops it. Reaching the goal is worth 1, water 0, and each
// step taken on the way shrinks what is left by the discount.
struct Ice {
	static constexpr double Slip = 0.1, Discount = 0.99;
	Grid grid;
	std::vector<uint8_t> water;
	int goal;

	Ice(const Grid &g, int target) : grid(g), water(g.size(), 0), goal(target) {}

	int slide(int c, Dir d) const
	{
		int n = grid.step(c, d);
		return n < 0 ? c : n;
	}
	bool over(int c) const { return c == goal || water[c]; }
	static Dir left(Dir d) { return d == East ? North : d == North ? West : d == West ? South : East; }
	Dir slipped(Dir d, Rng &rng) const
	{
		int r = rng.below(10);
		return r == 0 ? left(d) : r == 1 ? opposite(left(d)) : d;
	}
};
// ANCHOR_END: yard

// ANCHOR: values
// Value iteration: a cell is worth what its best move is worth, on average over
// where the move may end. Apply that over and over until nothing moves.
class ValueIteration {
public:
	std::vector<double> value;
	int sweeps = 0;

	static double worth(const Ice &ice, const std::vector<double> &value, int c, Dir d)
	{
		auto at = [&](Dir way) {
			int n = ice.slide(c, way);
			return n == ice.goal ? 1.0 : ice.water[n] ? 0.0 : Ice::Discount * value[n];
		};
		Dir side = Ice::left(d);
		return (1 - 2 * Ice::Slip) * at(d) + Ice::Slip * (at(side) + at(opposite(side)));
	}

	void solve(const Ice &ice, double tolerance = 1e-7)
	{
		value.assign(ice.grid.size(), 0);
		// Cells near the goal first, so that one sweep carries values far.
		std::vector<int> dist = distances(ice.grid, ice.goal), order;
		for (int c = 0; c < ice.grid.size(); c++)
			if (!ice.over(c) && dist[c] >= 0) order.push_back(c);
		std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return dist[a] < dist[b]; });
		double change = 1;
		for (sweeps = 0; change > tolerance && sweeps < 1000; sweeps++) {
			change = 0;
			for (int c : order) {
				double best = 0;
				for (int d = 0; d < 4; d++) best = std::max(best, worth(ice, value, c, Dir(d)));
				change = std::max(change, best - value[c]);
				value[c] = best;
			}
		}
	}

	Dir best(const Ice &ice, int c) const
	{
		Dir move = East;
		double top = -1;
		for (int d = 0; d < 4; d++) {
			double w = worth(ice, value, c, Dir(d));
			if (w > top) {
				top = w;
				move = Dir(d);
			}
		}
		return move;
	}
};
// ANCHOR_END: values

// ANCHOR: q
// Q-learning is told none of this. It walks about, and after every step nudges
// its guess for that cell and move towards what it has just seen.
class QLearning {
public:
	std::vector<float> q;   // four per cell
	long episodes = 0;

	explicit QLearning(int cells) : q(size_t(cells) * 4, 0) {}

	void episode(const Ice &ice, Rng &rng)
	{
		// Start anywhere, so that every part of the yard gets visited.
		int c = rng.below(ice.grid.size());
		for (int t = 0; t < 200 && !ice.over(c); t++) {
			Dir d = rng.below(5) == 0 ? Dir(rng.below(4)) : best(c, rng);
			int n = ice.slide(c, ice.slipped(d, rng));
			double seen = n == ice.goal ? 1.0 : ice.water[n] ? 0.0 : Ice::Discount * top(n);
			q[c * 4 + d] += float(0.1 * (seen - q[c * 4 + d]));
			c = n;
		}
		episodes++;
	}

	float top(int c) const { return *std::max_element(&q[c * 4], &q[c * 4] + 4); }

	// Ties are broken at random: at first every move looks the same.
	Dir best(int c, Rng &rng) const
	{
		float most = top(c);
		int ties[4], n = 0;
		for (int d = 0; d < 4; d++)
			if (q[c * 4 + d] == most) ties[n++] = d;
		return Dir(ties[rng.below(n)]);
	}
};
// ANCHOR_END: q

class BlackIce : public Game {
public:
	int player, turns;
	bool learning = false;
	std::unique_ptr<Ice> ice;
	ValueIteration exact;
	std::unique_ptr<QLearning> learner;

	BlackIce(int size, uint32_t seed) : Game(size, size, seed), practice(seed * 2654435761u + 1)
	{
		player = grid.cell(0, 0);
		int goal = grid.cell(grid.width() - 1, grid.height() - 1);
		// Keep a map on which the goal is within reach of a careful walker. The
		// last one tried has neither walls nor water, so there always is one.
		const Grid open = grid;
		for (int attempt = 0;; attempt++) {
			bool bare = attempt == 20;
			grid = open;
			if (!bare) scatter(grid.size() / 40);
			ice.reset(new Ice(grid, goal));
			for (int c = 0; c < grid.size(); c++)
				ice->water[c] = !bare && rng.below(100) < 8 && grid.manhattan(c, player) > 2 &&
				                grid.manhattan(c, goal) > 2;
			exact.solve(*ice);
			if (bare || exact.value[player] > std::pow(Ice::Discount, 4 * (size + size)) / 2) break;
		}
		learner.reset(new QLearning(grid.size()));
		turns = 4 * (grid.width() + grid.height());
		focus = player;
		describe("");
	}

	void mode() override
	{
		learning = !learning;
		describe("");
	}

	void tick(Dir key) override
	{
		// The learner practises while you think.
		if (learning && overlay) {
			for (int i = 0; i < 100; i++) learner->episode(*ice, practice);
			describe(last);
		}
		if (result != Playing || key == NoDir) return;
		Dir went = ice->slipped(key, rng);
		player = ice->slide(player, went);
		focus = player;
		--turns;
		if (player == ice->goal) result = Won;
		else if (ice->water[player] || !turns) result = Lost;
		describe(went == key ? "" : "You slipped. ");
	}

	// How often the learner's choice is as good as the best one.
	double agreement() const
	{
		int cells = 0, same = 0;
		Rng any(1);
		for (int c = 0; c < grid.size(); c++) {
			if (ice->over(c) || exact.value[c] <= 0) continue;
			cells++;
			same += ValueIteration::worth(*ice, exact.value, c, learner->best(c, any)) >= exact.value[c] - 1e-3;
		}
		return cells ? double(same) / cells : 1;
	}

protected:
	void draw(Frame &f) override
	{
		for (int c = 0; c < grid.size(); c++)
			if (ice->water[c]) f.floor[c] = Water;
		if (overlay) {
			Rng any(1);
			for (int c = 0; c < grid.size(); c++) {
				if (ice->over(c)) continue;
				double v = learning ? learner->top(c) : exact.value[c];
				if (v <= 0) continue;
				f.mark(Tint, cx(c), cy(c), float(0.05 + 0.55 * std::pow(v, 3)));
				// A short stroke from a dot, towards the preferred move.
				Dir d = learning ? learner->best(c, any) : exact.best(*ice, c);
				f.mark(Dot, cx(c), cy(c), 0.08f);
				f.mark(Line, cx(c), cy(c), cx(c) + 0.4f * ((d == East) - (d == West)),
				       cy(c) + 0.4f * ((d == North) - (d == South)));
			}
		}
		f.sprite(cx(ice->goal), cy(ice->goal), Green, NoDir);
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	Rng practice;   // the learner's own, so that practising does not change your luck
	std::string last;

	void describe(const std::string &news)
	{
		last = news;
		status = news + std::to_string(turns) + " moves left.";
		if (result == Lost && ice->water[player]) status = news + "You are in the water.";
		if (result == Won) status = news + "You are across.";
		if (!overlay) return;
		if (learning)
			status += " Q-learning: " + std::to_string(learner->episodes) + " walks, " +
			          std::to_string(int(agreement() * 100 + 0.5)) + "% of cells as good as the best.";
		else
			status += " Value iteration: " + std::to_string(exact.sweeps) + " sweeps.";
	}
};

}
