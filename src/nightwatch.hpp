// Night Watch: a guard and a thief who plays perfectly. Every position of the
// game is solved by retrograde analysis, from the captures backwards.
#pragma once
#include "game.hpp"
#include "path.hpp"

namespace arcade {

// ANCHOR: position
// The guard moves one cell or waits, then the thief does the same. Every third
// turn the thief rests, so the guard is the faster of the two. A position is the
// two cells, the point reached in that cycle of three, and who is to move.
class Pursuit {
public:
	static constexpr int Rest = 2;          // the phase in which the thief stays
	static constexpr uint16_t Never = 0xffff;

	explicit Pursuit(const Grid &g) : grid(g), n(g.size()) { solve(); }

	// Turns until capture with the guard to move, or Never.
	int guardValue(int guard, int thief, int phase) const { return mine[index(guard, thief, phase)]; }
	// Turns still needed after this one, with the thief to move.
	int thiefValue(int guard, int thief, int phase) const { return theirs[index(guard, thief, phase)]; }

	// The cells that one mover can reach: a neighbour, or its own.
	int options(int c, int out[5]) const
	{
		int count = 0;
		out[count++] = c;
		for (int d = 0; d < 4; d++) {
			int to = grid.step(c, Dir(d));
			if (to >= 0) out[count++] = to;
		}
		return count;
	}
	// ANCHOR_END: position

	int guardMove(int guard, int thief, int phase) const
	{
		int out[5], best = guard, value = Never + 1;
		for (int i = 0, count = options(guard, out); i < count; i++) {
			int v = out[i] == thief ? -1 : thiefValue(out[i], thief, phase);
			if (v < value) {
				value = v;
				best = out[i];
			}
		}
		return best;
	}

	// Put off capture as long as can be. Among equals, keep away.
	int thiefMove(int guard, int thief, int phase) const
	{
		if (phase == Rest) return thief;
		std::vector<int> away = distances(grid, guard);
		int out[5], best = thief;
		long long score = -1;
		for (int i = 0, count = options(thief, out); i < count; i++) {
			if (out[i] == guard) continue;
			long long s = (long long)(guardValue(guard, out[i], phase + 1)) * 100000 + away[out[i]];
			if (s > score) {
				score = s;
				best = out[i];
			}
		}
		return best;
	}

private:
	Grid grid;
	int n;
	std::vector<uint16_t> mine, theirs;

	size_t index(int guard, int thief, int phase) const { return (size_t(guard) * n + thief) * 3 + phase; }

	// ANCHOR: retrograde
	// Work backwards, one turn at a time. A guard to move wins in k turns if it
	// has a move to a position worth k - 1. A thief to move is lost in k only
	// when its last way out is shown to be lost, so each such position keeps a
	// count of the moves not yet refuted.
	void solve()
	{
		mine.assign(size_t(n) * n * 3, Never);
		theirs.assign(mine.size(), Never);
		std::vector<uint8_t> ways(mine.size(), 0);
		int out[5];
		for (int g = 0; g < n; g++)
			for (int t = 0; t < n; t++) {
				int count = 0;
				for (int i = 0, m = options(t, out); i < m; i++) count += out[i] != g;
				for (int p = 0; p < 3; p++) ways[index(g, t, p)] = uint8_t(p == Rest ? 1 : count);
			}

		std::vector<size_t> now, later;
		// Positions one turn from capture: the thief is within the guard's reach.
		for (int t = 0; t < n; t++)
			for (int i = 0, m = options(t, out); i < m; i++)
				if (out[i] != t)
					for (int p = 0; p < 3; p++) {
						mine[index(out[i], t, p)] = 1;
						now.push_back(index(out[i], t, p));
					}

		for (int k = 1; !now.empty() && k < Never - 1; k++) {
			later.clear();
			for (size_t at : now) {   // a guard position worth k
				int p = int(at % 3), t = int(at / 3 % n), g = int(at / 3 / n);
				// Which thief positions lead here?
				int before = (p + 2) % 3, from[5];
				int m = before == Rest ? 1 : options(t, from);
				if (before == Rest) from[0] = t;
				for (int i = 0; i < m; i++) {
					int t0 = from[i];
					if (t0 == g) continue;
					size_t lost = index(g, t0, before);
					if (theirs[lost] != Never || --ways[lost]) continue;
					theirs[lost] = uint16_t(k);
					// And which guard positions lead to that one?
					int back[5];
					for (int j = 0, r = options(g, back); j < r; j++) {
						size_t won = index(back[j], t0, before);
						if (back[j] == t0 || mine[won] != Never) continue;
						mine[won] = uint16_t(k + 1);
						later.push_back(won);
					}
				}
			}
			now.swap(later);
		}
	}
	// ANCHOR_END: retrograde
};

class NightWatch : public Game {
public:
	static constexpr int MaxSide = 32;   // 32 has 6 million positions; 256 would have 25 billion
	int guard = 0, thief = 0, phase = 0, turns = 0;
	std::unique_ptr<Pursuit> solved;

	NightWatch(int size, uint32_t seed) : Game(std::min(size, MaxSide), std::min(size, MaxSide), seed)
	{
		// A map on which the guard can win from the start.
		for (int attempt = 0;; attempt++) {
			Grid open(grid.width(), grid.height());
			grid = open;
			if (attempt < 20) scatter(grid.size() / 40);
			solved.reset(new Pursuit(grid));
			std::vector<int> dist = distances(grid, guard = grid.cell(0, 0));
			int fewest = Pursuit::Never;
			thief = -1;
			for (int tries = 0; tries < 200; tries++) {
				int c = rng.below(grid.size());
				if (dist[c] < grid.width() || solved->guardValue(guard, c, 0) >= fewest) continue;
				thief = c;
				break;
			}
			if (thief >= 0) break;
		}
		int needed = solved->guardValue(guard, thief, 0);
		turns = needed + needed / 8 + 1;
		focus = guard;
		describe();
	}

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir || grid.step(guard, key) < 0) return;
		turn(grid.step(guard, key));
	}

	void act() override
	{
		if (result == Playing) turn(guard);
	}

protected:
	void draw(Frame &f) override
	{
		if (overlay && result == Playing) {
			// How long the capture would take from each cell, the thief where it is.
			int longest = 1;
			for (int c = 0; c < grid.size(); c++) {
				int v = solved->guardValue(c, thief, phase);
				if (v != Pursuit::Never) longest = std::max(longest, v);
			}
			for (int c = 0; c < grid.size(); c++) {
				int v = solved->guardValue(c, thief, phase);
				if (c != thief && v != Pursuit::Never) f.mark(Tint, cx(c), cy(c), 0.6f - 0.55f * v / longest);
			}
			// And what each move from here is worth, counted in turns.
			int out[5];
			for (int i = 0, count = solved->options(guard, out); i < count; i++) {
				int c = out[i];
				if (c == thief) continue;
				int v = solved->thiefValue(c, thief, phase);
				if (v != Pursuit::Never) f.mark(Text, cx(c), cy(c), float(v + 1));
			}
		}
		f.sprite(cx(thief), cy(thief), Red, NoDir);
		f.sprite(cx(guard), cy(guard), Yellow, NoDir);
	}

private:
	void turn(int to)
	{
		guard = to;
		focus = guard;
		--turns;
		if (guard == thief) {
			result = Won;
		} else {
			thief = solved->thiefMove(guard, thief, phase);
			phase = (phase + 1) % 3;
			if (!turns) result = Lost;
		}
		describe();
	}

	void describe()
	{
		if (result == Won) {
			status = "You caught the thief.";
			return;
		}
		status = std::to_string(turns) + " turns left. " +
		         (phase == Pursuit::Rest ? "The thief rests this turn." : "The thief will move.");
		if (overlay) {
			int v = solved->guardValue(guard, thief, phase);
			status += v == Pursuit::Never ? " It can now escape for ever."
			                              : " Perfect play catches it in " + std::to_string(v) + ".";
		}
	}
};

}
