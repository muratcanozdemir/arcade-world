// Paper Round: deliver to every house and come home, some before a deadline.
// Your rival plans its round by simulated annealing.
#pragma once
#include <cmath>
#include "game.hpp"
#include "path.hpp"

namespace arcade {

// The houses, and how far it is from each to each. Stop 0 is home.
struct Errands {
	static constexpr int Penalty = 10;   // for every step that a house waits past its time
	int n = 0;
	std::vector<int> dist;
	std::vector<int> due;   // 0 for no deadline
	int between(int a, int b) const { return dist[size_t(a) * n + b]; }

	// Steps walked and penalties, for calling at the houses in this order.
	long cost(const std::vector<int> &order) const
	{
		long t = 0, late = 0;
		int at = 0;
		for (int stop : order) {
			t += between(at, stop);
			if (due[stop] && t > due[stop]) late += t - due[stop];
			at = stop;
		}
		return t + between(at, 0) + Penalty * late;
	}
};

// ANCHOR: anneal
// Change the order a little. Keep a change that helps, and sometimes one that
// hurts: the more often the hotter it is, and the less the worse it is.
class Annealer {
public:
	std::vector<int> order, best;
	long cost = 0, bestCost = 0;
	double temperature, cooling;

	Annealer(const Errands &e, double start, double cooling_) : temperature(start), cooling(cooling_), errands(e)
	{
		for (int i = 1; i < e.n; i++) order.push_back(i);
		best = order;
		cost = bestCost = e.cost(order);
	}

	void step(Rng &rng)
	{
		int n = int(order.size());
		std::vector<int> next = order;
		int i = rng.below(n), j = rng.below(n);
		if (rng.below(2)) {   // turn a stretch round (2-opt)
			std::reverse(next.begin() + std::min(i, j), next.begin() + std::max(i, j) + 1);
		} else {              // move one house elsewhere
			int house = next[i];
			next.erase(next.begin() + i);
			next.insert(next.begin() + j, house);
		}
		long c = errands.cost(next);
		double chance = temperature > 1e-9 ? std::exp(double(cost - c) / temperature) : 0;
		if (c <= cost || rng.next() < chance * 4294967295.0) {
			order.swap(next);
			cost = c;
			if (c < bestCost) {
				best = order;
				bestCost = c;
			}
		}
		temperature *= cooling;
	}

private:
	const Errands &errands;
};
// ANCHOR_END: anneal

class PaperRound : public Game {
public:
	static constexpr int MaxSide = 64, Iterations = 60000;
	Errands errands;
	std::vector<int> house;   // the cell of each stop
	std::vector<uint8_t> done;
	std::vector<int> route;   // the rival's order
	long par = 0;             // what its round costs
	int player, rival, steps = 0;
	long late = 0;
	bool greedy = false;      // the demonstration never accepts a worse order

	PaperRound(int size, uint32_t seed)
	    : Game(std::max(8, std::min(size, MaxSide)), std::max(8, std::min(size, MaxSide)), seed)
	{
		scatter(grid.size() / 30);
		player = rival = grid.cell(grid.width() / 2, grid.height() / 2);
		house.push_back(player);
		std::vector<int> reach = distances(grid, player);
		int want = 1 + std::max(10, std::min(30, grid.width() * 3 / 4));
		while (int(house.size()) < want) {
			int c = rng.below(grid.size());
			if (reach[c] > 0 && std::find(house.begin(), house.end(), c) == house.end()) house.push_back(c);
		}
		errands.n = want;
		errands.dist.resize(size_t(want) * want);
		errands.due.assign(want, 0);
		for (int a = 0; a < want; a++) {
			fields.push_back(distances(grid, house[a]));
			for (int b = 0; b < want; b++) errands.dist[size_t(a) * want + b] = fields[a][house[b]];
		}
		deadlines();
		route = plan(false, rng);
		par = errands.cost(route);
		done.assign(want, 0);
		done[0] = 1;
		focus = player;
		describe();
	}

	// ANCHOR: plan
	// Start hot enough to cross the whole yard's worth of mistakes and cool to
	// well under one step.
	std::vector<int> plan(bool noWorse, Rng &r) const
	{
		Annealer a(errands, noWorse ? 0 : grid.width() * 4.0, std::pow(0.05 / (grid.width() * 4.0), 1.0 / Iterations));
		for (int i = 0; i < Iterations; i++) a.step(r);
		return a.best;
	}
	// ANCHOR_END: plan

	void mode() override
	{
		greedy = !greedy;
		demo.reset();
	}

	void tick(Dir key) override
	{
		if (overlay) {
			replay();
			return;
		}
		if (result != Playing) return;
		demo.reset();
		if (key != NoDir && grid.step(player, key) >= 0) {
			player = grid.step(player, key);
			steps++;
			walkRival();
			for (int i = 1; i < errands.n; i++)
				if (house[i] == player && !done[i]) {
					done[i] = 1;
					if (errands.due[i] && steps > errands.due[i]) late += steps - errands.due[i];
				}
			// Home again with nothing left to deliver.
			if (player == house[0] && std::count(done.begin(), done.end(), 0) == 0)
				result = spent() <= par + par / 10 ? Won : Lost;
		}
		focus = player;
		describe();
	}

	long spent() const { return steps + Errands::Penalty * late; }

protected:
	void draw(Frame &f) override
	{
		f.floor[house[0]] = Pen;
		for (int i = 1; i < errands.n; i++) {
			f.floor[house[i]] = done[i] ? uint8_t(Seen) : errands.due[i] ? uint8_t(RivalFence) : uint8_t(Vault);
			if (!done[i] && errands.due[i]) f.mark(Text, cx(house[i]), cy(house[i]), float(errands.due[i]));
		}
		if (overlay && demo) {
			int at = 0;
			for (int stop : demo->annealer.order) {
				f.mark(Line, cx(house[at]), cy(house[at]), cx(house[stop]), cy(house[stop]));
				at = stop;
			}
			f.mark(Line, cx(house[at]), cy(house[at]), cx(house[0]), cy(house[0]));
			// The thermometer, up the western edge.
			double hot = demo->annealer.temperature / (grid.width() * 4.0);
			float top = float((grid.height() - 1) * std::max(0.0, 1 + std::log10(std::max(1e-9, hot)) / 4));
			f.mark(Line, 0, 0, 0, top);
			f.mark(Ring, 0, top, 0.3f);
		}
		f.sprite(cx(rival), cy(rival), Red, NoDir);
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	std::vector<std::vector<int> > fields;   // from each stop, for the rival to walk
	size_t leg = 0;

	struct Demo {
		Annealer annealer;
		Rng rng;
		int done = 0;
	};
	std::unique_ptr<Demo> demo;

	// Deadlines that some round can meet: a short round, shuffled a little so
	// that keeping them means leaving the shortest way, sets the times.
	void deadlines()
	{
		std::vector<int> order = plan(false, rng);
		for (int i = 0; i < 2; i++)
			std::swap(order[rng.below(int(order.size()))], order[rng.below(int(order.size()))]);
		int t = 0, at = 0;
		for (int stop : order) {
			t += errands.between(at, stop);
			if (rng.below(5) < 2) errands.due[stop] = t + t / 10 + 2;
			at = stop;
		}
	}

	void walkRival()
	{
		int target = leg < route.size() ? route[leg] : 0;
		if (rival != house[target]) rival = grid.step(rival, downhill(grid, fields[target], rival));
		if (rival == house[target] && leg < route.size()) leg++;
	}

	// The same annealing again, slowly enough to watch.
	void replay()
	{
		if (!demo)
			demo.reset(new Demo{ Annealer(errands, greedy ? 0 : grid.width() * 4.0,
			                              std::pow(0.05 / (grid.width() * 4.0), 1.0 / Iterations)),
			                     Rng(rng.next()) });
		for (int i = 0; i < Iterations / 300 && demo->done < Iterations; i++, demo->done++) demo->annealer.step(demo->rng);
		status = std::string(greedy ? "Downhill only" : "Annealing") + ": " + std::to_string(demo->done) +
		         " changes tried, this order costs " + std::to_string(demo->annealer.cost) + ", best " +
		         std::to_string(demo->annealer.bestCost) + ".";
	}

	void describe()
	{
		std::string tally = std::to_string(spent()) + " spent, the rival's round costs " + std::to_string(par) + ".";
		if (result == Won) status = "Home in time: " + tally;
		else if (result == Lost) status = "Too dear: " + tally;
		else
			status = std::to_string(std::count(done.begin(), done.end(), 0)) + " houses left. " + tally;
	}
};

}
