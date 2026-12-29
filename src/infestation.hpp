// Infestation: pests raid your larder in waves, and each wave is bred from
// those of the last that got furthest.
#pragma once
#include <cmath>
#include "game.hpp"
#include "path.hpp"

namespace arcade {

// ANCHOR: genes
// How much a pest cares about each thing it can sense of a cell next to it.
enum Gene {
	Nearer,      // the cell is nearer the larder
	Smell,       // traps within two cells
	Dread,       // pests died there in the last wave
	Sideways,    // it lies to the east (less than nothing: to the west)
	Familiar,    // this pest has been there
	Genes
};
struct Genome {
	float w[Genes];
};
// ANCHOR_END: genes

struct Pest {
	Genome genome;
	int cell = -1, nearest = 0, age = 0;
	bool done = false, fed = false;
	std::vector<uint8_t> been;
	float fitness = 0;
};

// ANCHOR: breed
// The next generation. The two best go through unchanged; every other child has
// two parents, each the fitter of three chosen at random, takes each gene from
// one of them, and now and then has a gene nudged.
inline std::vector<Genome> breed(const std::vector<Pest> &wave, Rng &rng)
{
	std::vector<int> order(wave.size());
	for (size_t i = 0; i < order.size(); i++) order[i] = int(i);
	std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return wave[a].fitness > wave[b].fitness; });

	auto pick = [&]() -> const Genome & {
		int best = rng.below(int(wave.size()));
		for (int i = 0; i < 2; i++) {
			int other = rng.below(int(wave.size()));
			if (wave[other].fitness > wave[best].fitness) best = other;
		}
		return wave[best].genome;
	};
	std::vector<Genome> next;
	for (size_t i = 0; i < std::min<size_t>(2, wave.size()); i++) next.push_back(wave[order[i]].genome);
	while (next.size() < wave.size()) {
		const Genome &a = pick(), &b = pick();
		Genome child;
		for (int g = 0; g < Genes; g++) {
			child.w[g] = rng.below(2) ? a.w[g] : b.w[g];
			if (rng.below(8) == 0) child.w[g] += (rng.below(2001) - 1000) / 1000.0f;
		}
		next.push_back(child);
	}
	return next;
}
// ANCHOR_END: breed

class Infestation : public Game {
public:
	static constexpr int MaxSide = 64, Waves = 8;
	static constexpr int Charges = 2;   // the pests a trap takes before it is spent
	std::vector<Pest> pests;
	std::vector<uint8_t> trap;       // charges left in the trap of each cell
	std::vector<uint8_t> deaths;     // in the last wave
	std::vector<int> toLarder;
	int player, wave = 1, stock, food, count, released = 0;
	bool evolving = true;

	Infestation(int size, uint32_t seed)
	    : Game(std::min(size, MaxSide), std::min(size, MaxSide), seed), trap(grid.size(), 0), deaths(grid.size(), 0)
	{
		scatter(grid.size() / 24);
		int mid = grid.width() / 2;
		player = grid.cell(mid, grid.height() / 3);
		// Clear the way, so that the larder can be reached from the far side.
		std::vector<int> sources = { grid.cell(mid - 1, 0), grid.cell(mid, 0), grid.cell(mid + 1, 0) };
		for (int y = 0; y + 1 < grid.height(); y++) grid.setWall(grid.cell(mid, y), North, false);
		grid.setWall(sources[1], East, false);
		grid.setWall(sources[1], West, false);
		toLarder = distances(grid, sources[1]);
		count = std::max(16, std::min(120, grid.size() / 16));
		food = count / 2;
		stock = allowance();
		std::vector<Genome> first;
		for (int i = 0; i < count; i++) first.push_back(random());
		hatch(first);
		focus = player;
		describe();
	}

	bool larder(int c) const { return grid.y(c) == 0 && std::abs(grid.x(c) - grid.width() / 2) <= 1; }
	int allowance() const { return std::max(3, count / 3); }

	// F: with selection, or with every wave drawn at random.
	void mode() override
	{
		evolving = !evolving;
		describe();
	}

	void act() override
	{
		if (result != Playing || !stock || trap[player] || larder(player)) return;
		trap[player] = Charges;
		stock--;
		describe();
	}

	void tick(Dir key) override
	{
		if (result != Playing) return;
		if (key != NoDir && grid.step(player, key) >= 0) player = grid.step(player, key);
		focus = player;
		if (++ticks % 2) return;   // the pests move at half your speed

		if (released < count) pests[released++].cell = entry();
		bool busy = released < count;
		for (Pest &p : pests) {
			if (p.cell < 0 || p.done) continue;
			step(p);
			busy = busy || !p.done;
			if (p.fed && !food) result = Lost;
		}
		if (result == Playing && !busy) finishWave();
		describe();
	}

	// One move of one pest.
	void step(Pest &p)
	{
		// ANCHOR: choose
		int options[4], n = 0;
		double weight[4], total = 0;
		for (int d = 0; d < 4; d++) {
			int to = grid.step(p.cell, Dir(d));
			if (to < 0) continue;
			const float *w = p.genome.w;
			double score = w[Nearer] * (toLarder[p.cell] - toLarder[to]) + w[Smell] * smell(to) +
			               w[Dread] * std::min(3, int(deaths[to])) + w[Sideways] * ((d == East) - (d == West)) +
			               w[Familiar] * p.been[to];
			options[n] = to;
			total += weight[n++] = std::exp(std::max(-20.0, std::min(20.0, score)));
		}
		if (!n) {
			p.done = true;
			return;
		}
		double at = total * (rng.below(1 << 20) / double(1 << 20));
		int pick = 0;
		while (pick + 1 < n && at >= weight[pick]) at -= weight[pick++];
		// ANCHOR_END: choose
		p.cell = options[pick];
		p.been[p.cell] = 1;
		p.age++;
		p.nearest = std::min(p.nearest, toLarder[p.cell]);
		if (trap[p.cell]) {
			trap[p.cell]--;
			died[p.cell]++;
			p.done = true;
		} else if (larder(p.cell)) {
			p.done = p.fed = true;
			if (food) food--;
		} else if (p.age >= 3 * grid.height()) {
			p.done = true;
		}
	}

	// ANCHOR: fitness
	// How far of the way it came, and much more for getting there quickly.
	float fitness(const Pest &p) const
	{
		float far = float(std::max(1, start));
		float got = (far - p.nearest) / far;
		if (p.fed) got += 1 + 1 - p.age / float(3 * grid.height());
		return got;
	}
	// ANCHOR_END: fitness

	// Judge the wave and hatch the next.
	void finishWave()
	{
		float total = 0;
		for (Pest &p : pests) total += p.fitness = fitness(p);
		last = total / float(pests.size());
		std::vector<Genome> next;
		if (evolving) next = breed(pests, rng);
		else
			for (int i = 0; i < count; i++) next.push_back(random());
		deaths = died;
		if (wave == Waves) {
			result = Won;
			return;
		}
		wave++;
		stock = allowance();
		hatch(next);
	}
	float lastFitness() const { return last; }

protected:
	void draw(Frame &f) override
	{
		for (int x = 0; x < grid.width(); x++)
			if (larder(x)) f.floor[x] = Pen;
		for (int c = 0; c < grid.size(); c++) {
			if (trap[c]) {
				f.floor[c] = Barricade;
				f.mark(Text, cx(c), cy(c), float(trap[c]));
			}
			if (overlay && deaths[c]) f.mark(Tint, cx(c), cy(c), std::min(0.6f, 0.15f * deaths[c]));
		}
		for (const Pest &p : pests)
			if (p.cell >= 0 && !p.done) f.sprite(cx(p.cell), cy(p.cell), Red, NoDir);
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	long ticks = 0;
	int start = 0;
	float last = 0;
	std::vector<uint8_t> died;

	Genome random()
	{
		Genome g;
		for (int i = 0; i < Genes; i++) g.w[i] = (rng.below(2001) - 1000) / 1000.0f;
		return g;
	}

	int entry() { return grid.cell(rng.below(grid.width()), grid.height() - 1); }

	void hatch(const std::vector<Genome> &genomes)
	{
		pests.assign(genomes.size(), Pest());
		start = 0;
		for (int x = 0; x < grid.width(); x++) start = std::max(start, toLarder[grid.cell(x, grid.height() - 1)]);
		for (size_t i = 0; i < pests.size(); i++) {
			pests[i].genome = genomes[i];
			pests[i].been.assign(grid.size(), 0);
			pests[i].nearest = start;
		}
		released = 0;
		died.assign(grid.size(), 0);
	}

	// Traps within two steps as the crow flies, nearer ones counting more.
	float smell(int c) const
	{
		float s = 0;
		for (int dy = -2; dy <= 2; dy++)
			for (int dx = -2; dx <= 2; dx++) {
				int x = grid.x(c) + dx, y = grid.y(c) + dy, far = std::abs(dx) + std::abs(dy);
				if (far > 2 || x < 0 || y < 0 || x >= grid.width() || y >= grid.height()) continue;
				if (trap[grid.cell(x, y)]) s += 1.0f / (1 + far);
			}
		return s;
	}

	void describe()
	{
		float mean[Genes] = {};
		for (const Pest &p : pests)
			for (int g = 0; g < Genes; g++) mean[g] += p.genome.w[g] / float(pests.size());
		status = "Wave " + std::to_string(wave) + " of " + std::to_string(Waves) + ". " + std::to_string(food) +
		         " stores, " + std::to_string(stock) + " traps." + (evolving ? "" : " No selection.");
		if (result == Won) status = "You saw off all " + std::to_string(Waves) + " waves.";
		if (result == Lost) status = "The larder is bare, in wave " + std::to_string(wave) + ".";
		if (overlay) {
			const char *names[] = { "nearer", "smell", "dread", "east", "familiar" };
			status += " Mean genes:";
			for (int g = 0; g < Genes; g++) {
				int v = int(mean[g] * 10 + (mean[g] < 0 ? -0.5f : 0.5f));
				status += std::string(" ") + names[g] + " " + (v < 0 ? "-" : "+") + std::to_string(std::abs(v) / 10) + "." +
				          std::to_string(std::abs(v) % 10);
			}
		}
	}
};

}
