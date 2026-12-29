// Dead Calm: hunting a hidden submarine by noisy ranges. The belief about where
// it is comes from a particle filter, or from the exact Bayes filter.
#pragma once
#include <cmath>
#include "game.hpp"

namespace arcade {

// A standard normal number, by the method of Box and Muller.
inline double gaussian(Rng &rng)
{
	double u = (rng.next() % 1000000 + 1) / 1000001.0, v = (rng.next() % 1000000) / 1000000.0;
	return std::sqrt(-2 * std::log(u)) * std::cos(6.283185307179586 * v);
}

// ANCHOR: model
// What is known about the submarine before any ping: how it moves, and how
// wrong a range can be. Both filters use these and nothing else.
struct SonarModel {
	static constexpr double Moves = 0.5;   // chance that it tries to move

	// One turn of the submarine. A wall in the way keeps it where it is.
	static int move(const Grid &g, int c, Rng &rng)
	{
		if (rng.below(1000) >= int(Moves * 1000)) return c;
		int n = g.step(c, Dir(rng.below(4)));
		return n < 0 ? c : n;
	}
	static double range(const Grid &g, int a, int b) { return std::hypot(g.x(a) - g.x(b), g.y(a) - g.y(b)); }
	static double noise(double range) { return 1 + 0.12 * range; }
	static double likelihood(double reading, double range)
	{
		double s = noise(range), z = (reading - range) / s;
		return std::exp(-0.5 * z * z) / s;
	}
};
// ANCHOR_END: model

// ANCHOR: exact
// A probability for every cell: predict, then weigh by the reading.
class ExactFilter {
public:
	std::vector<double> belief;

	void reset(const Grid &g) { belief.assign(g.size(), 1.0 / g.size()); }

	void predict(const Grid &g)
	{
		next.assign(g.size(), 0);
		for (int c = 0; c < g.size(); c++) {
			next[c] += belief[c] * (1 - SonarModel::Moves);
			for (int d = 0; d < 4; d++) {
				int n = g.step(c, Dir(d));
				next[n < 0 ? c : n] += belief[c] * SonarModel::Moves / 4;
			}
		}
		belief.swap(next);
	}

	void update(const Grid &g, int ship, double reading)
	{
		double total = 0;
		for (int c = 0; c < g.size(); c++) {
			belief[c] *= SonarModel::likelihood(reading, SonarModel::range(g, c, ship));
			total += belief[c];
		}
		// A reading that nothing explains tells nothing: start again.
		if (total < 1e-300) reset(g);
		else for (double &b : belief) b /= total;
	}

private:
	std::vector<double> next;
};
// ANCHOR_END: exact

// ANCHOR: particle
// Many guesses, each moved as the submarine moves. A reading weighs them, and
// resampling copies the good ones and drops the rest.
class ParticleFilter {
public:
	std::vector<int> particles;

	void reset(const Grid &g, int count, Rng &rng)
	{
		particles.resize(count);
		for (int &p : particles) p = rng.below(g.size());
	}

	void predict(const Grid &g, Rng &rng)
	{
		for (int &p : particles) p = SonarModel::move(g, p, rng);
	}

	void update(const Grid &g, int ship, double reading, Rng &rng)
	{
		weight.resize(particles.size());
		double total = 0;
		for (size_t i = 0; i < particles.size(); i++)
			weight[i] = total += SonarModel::likelihood(reading, SonarModel::range(g, particles[i], ship));
		if (total < 1e-300) {
			reset(g, int(particles.size()), rng);
			return;
		}
		// Systematic resampling: one random offset, then equal strides.
		double stride = total / particles.size();
		double at = stride * (rng.next() % 1000000) / 1000000.0;
		drawn.resize(particles.size());
		for (size_t i = 0, j = 0; i < drawn.size(); i++, at += stride) {
			while (j + 1 < weight.size() && weight[j] < at) j++;
			drawn[i] = particles[j];
		}
		particles.swap(drawn);
	}

	// The share of particles in each cell.
	std::vector<double> belief(const Grid &g) const
	{
		std::vector<double> b(g.size(), 0);
		for (int p : particles) b[p] += 1.0 / particles.size();
		return b;
	}

private:
	std::vector<double> weight;
	std::vector<int> drawn;
};
// ANCHOR_END: particle

class DeadCalm : public Game {
public:
	int ship, sub, charges = 6, turns;
	bool exact = false;
	ExactFilter bayes;
	ParticleFilter cloud;
	double reading = 0;

	DeadCalm(int size, uint32_t seed) : Game(size, size, seed)
	{
		scatter(grid.size() / 60);
		ship = grid.cell(1, 1);
		do sub = rng.below(grid.size());
		while (grid.manhattan(ship, sub) < grid.width() / 2);
		turns = 20 + 5 * grid.width();
		bayes.reset(grid);
		cloud.reset(grid, std::max(3000, std::min(30000, grid.size())), rng);
		ping();
		focus = ship;
		describe("");
	}

	void mode() override
	{
		exact = !exact;
		describe("");
	}

	// ANCHOR: deadcalm
	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir || grid.step(ship, key) < 0) return;
		ship = grid.step(ship, key);
		focus = ship;
		pass("");
	}

	// A depth charge reaches its own cell and the eight round it.
	void act() override
	{
		if (result != Playing) return;
		charges--;
		if (inBlast(sub)) {
			result = Won;
			describe("Direct hit.");
		} else if (!charges) {
			result = Lost;
			describe("The last charge missed.");
		} else {
			pass("Missed. ");
		}
	}
	// ANCHOR_END: deadcalm

	bool inBlast(int c) const
	{
		return std::abs(grid.x(c) - grid.x(ship)) <= 1 && std::abs(grid.y(c) - grid.y(ship)) <= 1;
	}
	std::vector<double> belief() const { return exact ? bayes.belief : cloud.belief(grid); }

protected:
	void draw(Frame &f) override
	{
		if (overlay || result != Playing) {
			std::vector<double> b = belief();
			double top = *std::max_element(b.begin(), b.end());
			for (int c = 0; c < grid.size(); c++)
				if (b[c] > top / 100) f.mark(Tint, cx(c), cy(c), float(0.05 + 0.75 * std::sqrt(b[c] / top)));
		}
		if (result != Playing) f.sprite(cx(sub), cy(sub), Red, NoDir);
		f.sprite(cx(ship), cy(ship), Yellow, NoDir);
	}

private:
	// The turn passes: the submarine moves, and there is a new ping.
	void pass(const std::string &news)
	{
		if (--turns == 0) {
			result = Lost;
			describe("The submarine slipped away.");
			return;
		}
		sub = SonarModel::move(grid, sub, rng);
		bayes.predict(grid);
		cloud.predict(grid, rng);
		ping();
		describe(news);
	}

	void ping()
	{
		double r = SonarModel::range(grid, ship, sub);
		reading = std::max(0.0, r + SonarModel::noise(r) * gaussian(rng));
		bayes.update(grid, ship, reading);
		cloud.update(grid, ship, reading, rng);
	}

	void describe(const std::string &news)
	{
		status = news + (news.empty() ? "" : " ") + "Range " + std::to_string(int(reading + 0.5)) + ". " +
		         std::to_string(charges) + " charges, " + std::to_string(turns) + " turns.";
		if (overlay && result == Playing) {
			std::vector<double> b = belief();
			double hit = 0;
			for (int c = 0; c < grid.size(); c++)
				if (inBlast(c)) hit += b[c];
			status += std::string(exact ? " Exact filter" : " Particle filter") + ": " +
			          std::to_string(int(hit * 100 + 0.5)) + "% chance of a hit here.";
		}
	}
};

}
