// Gas Leak: walk past pockets of gas that only their neighbours' readings give
// away. The solver propagates constraints and then counts the models.
#pragma once
#include <cmath>
#include "game.hpp"
#include "path.hpp"

namespace arcade {

// ANCHOR: constraint
// "Of these unknown cells, exactly `gas` hold gas."
struct Constraint {
	std::vector<int> cells;
	int gas;
};
// ANCHOR_END: constraint

// Each cell holds gas with probability `density`, independently. Given what the
// readings say, this finds the chance for every cell.
class Deduction {
public:
	std::vector<double> chance;   // of gas
	std::vector<uint8_t> proven;  // chance is exactly 0 or 1, and shown to be
	long nodes = 0;               // of the last search
	bool complete = true;         // no group was too large to count

	static constexpr long Budget = 200000;   // search nodes for one group

	void solve(int cells, std::vector<Constraint> constraints, const std::vector<int> &safe, double density)
	{
		chance.assign(cells, density);
		proven.assign(cells, 0);
		nodes = 0;
		complete = true;
		for (int c : safe) settle(c, 0);
		propagate(constraints);
		count(cells, constraints, density);
	}

private:
	void settle(int c, int gas)
	{
		chance[c] = gas;
		proven[c] = 1;
	}

	// ANCHOR: propagate
	// Take settled cells out of the constraints. One that then needs no gas, or
	// gas in every cell left, settles the rest; repeat until nothing changes.
	void propagate(std::vector<Constraint> &constraints)
	{
		for (bool changed = true; changed;) {
			changed = false;
			for (Constraint &k : constraints) {
				std::vector<int> open;
				for (int c : k.cells) {
					if (proven[c]) k.gas -= chance[c] > 0.5;
					else open.push_back(c);
				}
				k.cells.swap(open);
				if (!k.cells.empty() && (k.gas == 0 || k.gas == int(k.cells.size()))) {
					for (int c : k.cells) settle(c, k.gas != 0);
					k.cells.clear();
					k.gas = 0;
					changed = true;
				}
			}
		}
	}
	// ANCHOR_END: propagate

	// Constraints that share no cells are independent, so each group of linked
	// ones is counted by itself.
	void count(int cells, const std::vector<Constraint> &constraints, double density)
	{
		std::vector<std::vector<int> > of(cells);   // the constraints on a cell
		for (size_t i = 0; i < constraints.size(); i++)
			for (int c : constraints[i].cells) of[c].push_back(int(i));
		std::vector<uint8_t> grouped(cells, 0);
		for (int first = 0; first < cells; first++) {
			if (of[first].empty() || grouped[first]) continue;
			// Breadth first, so that constraints fill up early and prune.
			Group group;
			group.vars.push_back(first);
			grouped[first] = 1;
			for (size_t head = 0; head < group.vars.size(); head++)
				for (int i : of[group.vars[head]])
					for (int c : constraints[i].cells)
						if (!grouped[c]) {
							grouped[c] = 1;
							group.vars.push_back(c);
						}
			enumerate(group, of, constraints, density);
		}
	}

	struct Group {
		std::vector<int> vars;
		std::vector<uint8_t> value;
		std::vector<int> need, open;   // per constraint: gas still to place, cells unset
		std::vector<double> withGas;   // weight of the solutions with gas in a variable
		std::vector<int> hits;         // and how many of them there are
		double total = 0;
		int solutions = 0;
		long budget = Budget;
		double odds = 0;
	};

	// ANCHOR: count
	// Try each cell empty and with gas, abandoning a branch as soon as some
	// constraint cannot be met. A solution with k pockets weighs odds^k.
	void search(Group &g, const std::vector<std::vector<int> > &of, size_t at, double weight)
	{
		if (--g.budget < 0) return;
		nodes++;
		if (at == g.vars.size()) {
			g.total += weight;
			g.solutions++;
			for (size_t i = 0; i < at; i++)
				if (g.value[i]) {
					g.withGas[i] += weight;
					g.hits[i]++;
				}
			return;
		}
		const std::vector<int> &mine = of[g.vars[at]];
		for (int gas = 0; gas < 2; gas++) {
			bool fits = true;
			for (int i : mine) {
				g.need[i] -= gas;
				g.open[i]--;
				if (g.need[i] < 0 || g.need[i] > g.open[i]) fits = false;
			}
			if (fits) {
				g.value[at] = uint8_t(gas);
				search(g, of, at + 1, gas ? weight * g.odds : weight);
			}
			for (int i : mine) {
				g.need[i] += gas;
				g.open[i]++;
			}
		}
	}
	// ANCHOR_END: count

	void enumerate(Group &g, const std::vector<std::vector<int> > &of, const std::vector<Constraint> &constraints,
	               double density)
	{
		g.value.assign(g.vars.size(), 0);
		g.withGas.assign(g.vars.size(), 0);
		g.hits.assign(g.vars.size(), 0);
		g.need.resize(constraints.size());
		g.open.resize(constraints.size());
		for (int c : g.vars)
			for (int i : of[c]) {
				g.need[i] = constraints[i].gas;
				g.open[i] = int(constraints[i].cells.size());
			}
		g.odds = density / (1 - density);
		search(g, of, 0, 1);
		if (g.budget < 0 || !g.solutions) {
			complete = false;
			return;
		}
		for (size_t i = 0; i < g.vars.size(); i++) {
			int c = g.vars[i];
			chance[c] = g.withGas[i] / g.total;
			// Proof rests on the number of solutions, not on rounded weights.
			if (g.hits[i] == 0) settle(c, 0);
			else if (g.hits[i] == g.solutions) settle(c, 1);
		}
	}
};

class GasLeak : public Game {
public:
	static constexpr double Density = 0.15;
	int player, exit;
	std::vector<uint8_t> gas, seen;
	Deduction solver;

	GasLeak(int size, uint32_t seed) : Game(size, size, seed)
	{
		player = grid.cell(1, 1);
		exit = grid.cell(grid.width() - 2, grid.height() - 2);
		do {
			gas.assign(grid.size(), 0);
			for (int c = 0; c < grid.size(); c++)
				gas[c] = rng.below(1000) < int(Density * 1000) && grid.x(c) + grid.y(c) > 4 && c != exit;
		} while (!passable());
		seen.assign(grid.size(), 0);
		seen[player] = 1;
		focus = player;
		think();
	}

	// The eight cells round c.
	std::vector<int> around(int c) const
	{
		std::vector<int> out;
		for (int y = std::max(0, grid.y(c) - 1); y <= std::min(grid.height() - 1, grid.y(c) + 1); y++)
			for (int x = std::max(0, grid.x(c) - 1); x <= std::min(grid.width() - 1, grid.x(c) + 1); x++)
				if (grid.cell(x, y) != c) out.push_back(grid.cell(x, y));
		return out;
	}
	int reading(int c) const
	{
		int n = 0;
		for (int a : around(c)) n += gas[a];
		return n;
	}

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir || grid.step(player, key) < 0) return;
		player = grid.step(player, key);
		focus = player;
		if (gas[player]) {
			result = Lost;
			status = "Gas. The odds of it were " + percent(solver.chance[player]) + ".";
			return;
		}
		bool fresh = !seen[player];
		seen[player] = 1;
		if (player == exit) {
			result = Won;
			status = "You are out.";
		} else if (fresh) {
			think();
		}
	}

protected:
	void draw(Frame &f) override
	{
		for (int c = 0; c < grid.size(); c++) {
			if (seen[c]) {
				f.floor[c] = Seen;
				f.mark(Text, cx(c), cy(c), float(reading(c)));
			} else if (result != Playing && gas[c]) {
				f.floor[c] = Gas;
			}
			if (overlay && !seen[c] && result == Playing) {
				if (solver.proven[c] && solver.chance[c] < 0.5) f.mark(Dot, cx(c), cy(c), 0.2f);
				else if (solver.proven[c]) f.mark(Ring, cx(c), cy(c), 0.35f);
				else if (solver.chance[c] != Density) f.mark(Text, cx(c), cy(c), float(int(solver.chance[c] * 100 + 0.5)));
			}
		}
		f.sprite(cx(exit), cy(exit), Green, NoDir);
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	static std::string percent(double p) { return std::to_string(int(p * 100 + 0.5)) + "%"; }

	// Is there any way to the exit that meets no gas?
	bool passable() const
	{
		std::vector<uint8_t> met(grid.size(), 0);
		std::vector<int> queue(1, player);
		met[player] = 1;
		for (size_t head = 0; head < queue.size(); head++)
			for (int d = 0; d < 4; d++) {
				int n = grid.step(queue[head], Dir(d));
				if (n >= 0 && !met[n] && !gas[n]) {
					met[n] = 1;
					queue.push_back(n);
				}
			}
		return met[exit];
	}

	// The solver sees only what the player sees.
	void think()
	{
		std::vector<Constraint> constraints;
		std::vector<int> safe(1, exit);
		for (int c = 0; c < grid.size(); c++) {
			if (!seen[c]) continue;
			safe.push_back(c);
			constraints.push_back(Constraint{ around(c), reading(c) });
		}
		solver.solve(grid.size(), constraints, safe, Density);
		int clear = 0;
		for (int c = 0; c < grid.size(); c++) clear += !seen[c] && solver.proven[c] && solver.chance[c] < 0.5;
		status = "Reading " + std::to_string(reading(player)) + ".";
		if (overlay)
			status += " " + std::to_string(clear) + " cells proven safe, " + std::to_string(solver.nodes) + " search nodes.";
	}
};

}
