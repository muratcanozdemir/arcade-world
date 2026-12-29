// Smugglers: a bluffing game at a border. The guard's play is found by
// counterfactual regret minimisation.
#pragma once
#include <cstdio>
#include "game.hpp"

namespace arcade {

// ANCHOR: border
// Each night you are handed contraband or straw, with even chances, and only
// you know which. You go to a gate. The guard sees the gate, not the load, and
// searches you or waves you through. What you gain, the border loses.
struct Gate {
	int pay;            // contraband waved through
	int fine;           // contraband found
	int compensation;   // straw searched
};
// The numbers are chosen so that no gate is simply best: an equilibrium guard
// leaves either load worth 2 at every gate.
static constexpr Gate Gates[4] = { { 3, 1, 8 }, { 4, 1, 5 }, { 6, 2, 4 }, { 8, 4, 4 } };

inline int payoff(int gate, bool contraband, bool searched)
{
	const Gate &g = Gates[gate];
	if (contraband) return searched ? -g.fine : g.pay;
	return searched ? g.compensation : 0;
}
// ANCHOR_END: border

// ANCHOR: cfr
// Two players who improve against each other. Each keeps, for every choice, how
// much better it would have done by always taking it; that is its regret. It
// plays each choice in proportion to its positive regret. The average of what
// they play tends to an equilibrium.
class Cfr {
public:
	explicit Cfr(int gates) : n(gates) {}

	void train(int rounds)
	{
		for (int r = 0; r < rounds; r++) {
			double go[2][4], search[4];
			for (int load = 0; load < 2; load++) match(goRegret[load], go[load], n);
			for (int g = 0; g < n; g++) {
				double p[2];
				match(searchRegret[g], p, 2);
				search[g] = p[1];
			}
			iteration++;
			for (int load = 0; load < 2; load++) {   // the smuggler, knowing the load
				double worth[4], mean = 0;
				for (int g = 0; g < n; g++) {
					worth[g] = search[g] * payoff(g, load, true) + (1 - search[g]) * payoff(g, load, false);
					mean += go[load][g] * worth[g];
				}
				for (int g = 0; g < n; g++) {
					// Regrets that fall below nothing are forgotten (CFR+).
					goRegret[load][g] = std::max(0.0, goRegret[load][g] + 0.5 * (worth[g] - mean));
					goSum[load][g] += iteration * go[load][g];
				}
			}
			for (int g = 0; g < n; g++) {   // the guard, at each gate
				// Weighted by how likely chance and the smuggler were to come here.
				double waved = -0.5 * (go[0][g] * payoff(g, false, false) + go[1][g] * payoff(g, true, false));
				double searched = -0.5 * (go[0][g] * payoff(g, false, true) + go[1][g] * payoff(g, true, true));
				double mean = search[g] * searched + (1 - search[g]) * waved;
				searchRegret[g][0] = std::max(0.0, searchRegret[g][0] + waved - mean);
				searchRegret[g][1] = std::max(0.0, searchRegret[g][1] + searched - mean);
				searchSum[g] += iteration * search[g];
			}
			weight += iteration;
		}
	}
	// ANCHOR_END: cfr

	double goes(bool contraband, int gate) const { return weight ? goSum[contraband][gate] / weight : 1.0 / n; }
	double searches(int gate) const { return weight ? searchSum[gate] / weight : 0.5; }

	// ANCHOR: exploit
	// What the best smuggler gets a night against a guard who searches with
	// these chances.
	double bestSmuggler(const double *search) const
	{
		double total = 0;
		for (int load = 0; load < 2; load++) {
			double best = -1e9;
			for (int g = 0; g < n; g++)
				best = std::max(best, search[g] * payoff(g, load, true) + (1 - search[g]) * payoff(g, load, false));
			total += 0.5 * best;
		}
		return total;
	}
	// What a smuggler with these habits gets from the best guard.
	double bestGuard(const double go[2][4]) const
	{
		double total = 0;
		for (int g = 0; g < n; g++) {
			double waved = 0, searched = 0;
			for (int load = 0; load < 2; load++) {
				waved += 0.5 * go[load][g] * payoff(g, load, false);
				searched += 0.5 * go[load][g] * payoff(g, load, true);
			}
			total += std::min(waved, searched);
		}
		return total;
	}
	// ANCHOR_END: exploit

private:
	int n;
	long iteration = 0;
	double weight = 0;
	double goRegret[2][4] = {}, goSum[2][4] = {}, searchRegret[4][2] = {}, searchSum[4] = {};

	static void match(const double *regret, double *play, int count)
	{
		double total = 0;
		for (int i = 0; i < count; i++) total += regret[i];
		for (int i = 0; i < count; i++) play[i] = total > 0 ? regret[i] / total : 1.0 / count;
	}
};

class Smugglers : public Game {
public:
	static constexpr int Nights = 20, Target = 40;
	Cfr cfr;
	int gates, player, start, night = 1, score = 0;
	bool contraband = false, reading = false;
	int seen[2][4] = {};   // how often you brought each load to each gate
	int asked = -1;        // the gate of the last night
	bool wasSearched = false;

	Smugglers(int size, uint32_t seed)
	    : Game(size >= 24 ? 9 : 7, 5, seed), cfr(size >= 24 ? 4 : 3), gates(size >= 24 ? 4 : 3)
	{
		cfr.train(3000);
		// Walls between the gates, so that each is entered from below.
		for (int x = 0; x < grid.width(); x++) {
			int c = grid.cell(x, grid.height() - 1);
			grid.setWall(c, East, true);
			if (x % 2 == 0) grid.setWall(c, South, true);
		}
		start = player = grid.cell(grid.width() / 2, 0);
		focus = player;
		contraband = rng.below(2);
		describe("");
	}

	int gateCell(int gate) const { return grid.cell(2 * gate + 1, grid.height() - 1); }

	// F: a guard who plays the equilibrium, or one who studies your habits.
	void mode() override
	{
		reading = !reading;
		describe("");
	}

	// ANCHOR: reading
	// The chance that the guard searches you at this gate tonight.
	double suspicion(int gate) const
	{
		if (!reading) return cfr.searches(gate);
		// How often this gate has meant contraband, starting from what an
		// equilibrium smuggler would do, worth four nights of watching.
		double mix = cfr.goes(true, gate) + cfr.goes(false, gate);
		double prior = mix > 0 ? cfr.goes(true, gate) / mix : 0.5;
		double q = (seen[1][gate] + 4 * prior) / (seen[0][gate] + seen[1][gate] + 4.0);
		double ifSearched = q * payoff(gate, true, true) + (1 - q) * payoff(gate, false, true);
		double ifWaved = q * payoff(gate, true, false);
		if (std::fabs(ifSearched - ifWaved) < 0.25) return cfr.searches(gate);
		return ifSearched < ifWaved ? 1 : 0;
	}
	// ANCHOR_END: reading

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir || grid.step(player, key) < 0) return;
		player = grid.step(player, key);
		focus = player;
		for (int g = 0; g < gates; g++)
			if (player == gateCell(g)) cross(g);
	}

	void cross(int gate)
	{
		wasSearched = rng.below(10000) < int(suspicion(gate) * 10000);
		asked = gate;
		seen[contraband][gate]++;
		int gain = payoff(gate, contraband, wasSearched);
		score += gain;
		std::string what = wasSearched ? "Searched" : "Waved through";
		what += " with " + std::string(contraband ? "contraband" : "straw") + ": " +
		        (gain > 0 ? "+" : "") + std::to_string(gain) + ". ";
		player = start;
		focus = player;
		contraband = rng.below(2);
		if (night++ == Nights) result = score >= Target ? Won : Lost;
		describe(what);
	}

protected:
	void draw(Frame &f) override
	{
		for (int g = 0; g < gates; g++) {
			int c = gateCell(g);
			f.floor[c] = asked == g ? (wasSearched ? RivalFence : YourFence) : Vault;
			// What the gate pays, and under it, on request, how often it is searched.
			f.mark(Text, cx(c), cy(c), float(Gates[g].pay));
			if (overlay) f.mark(Text, cx(c), cy(c) - 1, float(int(suspicion(g) * 100 + 0.5)));
		}
		f.sprite(cx(player), cy(player), result == Playing && contraband ? Green : Yellow, NoDir);
	}

private:
	void describe(const std::string &last)
	{
		if (result != Playing) {
			status = last + "You made " + std::to_string(score) + " of the " + std::to_string(Target) + " needed.";
			return;
		}
		status = last + "Night " + std::to_string(night) + " of " + std::to_string(Nights) + ", " + std::to_string(score) +
		         " of " + std::to_string(Target) + ". You carry " + (contraband ? "CONTRABAND" : "straw") + ". The guard " +
		         (reading ? "studies your habits." : "plays the equilibrium.");
		if (overlay) {
			double go[2][4] = {};
			for (int load = 0; load < 2; load++) {
				int total = 0;
				for (int g = 0; g < gates; g++) total += seen[load][g];
				for (int g = 0; g < gates; g++) go[load][g] = total ? double(seen[load][g]) / total : cfr.goes(load, g);
			}
			char text[96];
			std::snprintf(text, sizeof text, " A guard who knew your habits would leave you %.2f a night.", cfr.bestGuard(go));
			status += text;
		}
	}
};

}
