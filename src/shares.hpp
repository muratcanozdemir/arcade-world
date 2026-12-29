// Unequal Shares: take turns walling a pen into two unequal pens. Whoever
// cannot build loses. The robot adds up one number for each pen.
#pragma once
#include "game.hpp"

namespace arcade {

// ANCHOR: grundy
// The Grundy value of every pen up to a size. A pen is worth the smallest
// number that none of its moves leads to, and two pens side by side are worth
// the exclusive or of their two numbers.
class Grundy {
public:
	Grundy(int width, int height) : w(width), v(size_t(width + 1) * (height + 1), 0)
	{
		std::vector<char> seen;
		for (int y = 1; y <= height; y++)
			for (int x = 1; x <= width; x++) {
				seen.assign(v.size(), 0);
				// Cuts past the middle repeat those before it, and the middle is barred.
				for (int a = 1; 2 * a < x; a++) seen[of(a, y) ^ of(x - a, y)] = 1;
				for (int a = 1; 2 * a < y; a++) seen[of(x, a) ^ of(x, y - a)] = 1;
				int m = 0;
				while (seen[m]) m++;
				v[size_t(y) * (w + 1) + x] = m;
			}
	}
	int of(int x, int y) const { return v[size_t(y) * (w + 1) + x]; }

private:
	int w;
	std::vector<int> v;
};
// ANCHOR_END: grundy

struct Pen4 {
	int x, y, w, h;
};
// A wall across pen number `pen`, leaving `at` cells west of it, or south.
struct PenCut {
	int pen;
	bool vertical;
	int at;
};

inline bool legalCut(const Pen4 &p, bool vertical, int at)
{
	int side = vertical ? p.w : p.h;
	return at >= 1 && at < side && 2 * at != side;
}

inline std::vector<PenCut> cutsOf(const std::vector<Pen4> &pens)
{
	std::vector<PenCut> out;
	for (int i = 0; i < int(pens.size()); i++)
		for (int vertical = 0; vertical < 2; vertical++)
			for (int at = 1; at < (vertical ? pens[i].w : pens[i].h); at++)
				if (legalCut(pens[i], vertical, at)) out.push_back({ i, vertical != 0, at });
	return out;
}

inline void split(std::vector<Pen4> &pens, const PenCut &c)
{
	Pen4 &p = pens[c.pen];
	Pen4 q = p;
	if (c.vertical) {
		p.w = c.at;
		q.x += c.at;
		q.w -= c.at;
	} else {
		p.h = c.at;
		q.y += c.at;
		q.h -= c.at;
	}
	pens.push_back(q);
}

class Shares : public Game {
public:
	static constexpr int MinSide = 8, MaxSide = 32;
	Grundy values;
	std::vector<Pen4> pens;
	int player;
	bool vertical = true;
	bool careless = false;   // the rival builds anywhere

	Shares(int size, uint32_t seed)
	    : Game(std::max(MinSide, std::min(size, MaxSide)), std::max(MinSide, std::min(size, MaxSide)), seed),
	      values(grid.width(), grid.height())
	{
		// A few walls to begin with, and a yard that the first builder can win.
		do {
			grid = Grid(grid.width(), grid.height());
			pens.assign(1, Pen4{ 0, 0, grid.width(), grid.height() });
			for (int i = 0; i < 2 + grid.width() / 8; i++) {
				std::vector<PenCut> all = cutsOf(pens);
				build(all[rng.below(int(all.size()))]);
			}
		} while (!sum() || cutsOf(pens).empty());
		player = grid.cell(grid.width() / 2, grid.height() / 2);
		focus = player;
		describe();
	}

	// ANCHOR: reply
	int sum() const
	{
		int s = 0;
		for (const Pen4 &p : pens) s ^= values.of(p.w, p.h);
		return s;
	}

	// A wall that leaves the sum at nothing, if there is one.
	bool winningCut(PenCut &out) const
	{
		int s = sum();
		for (const PenCut &c : cutsOf(pens)) {
			const Pen4 &p = pens[c.pen];
			int after = c.vertical ? values.of(c.at, p.h) ^ values.of(p.w - c.at, p.h)
			                       : values.of(p.w, c.at) ^ values.of(p.w, p.h - c.at);
			if ((s ^ values.of(p.w, p.h) ^ after) == 0) {
				out = c;
				return true;
			}
		}
		return false;
	}
	// ANCHOR_END: reply

	void mode() override { careless = !careless; describe(); }
	void rotate() override { vertical = !vertical; }

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir) return;
		// The cursor goes over walls.
		int x = grid.x(player) + (key == East) - (key == West), y = grid.y(player) + (key == North) - (key == South);
		if (x >= 0 && y >= 0 && x < grid.width() && y < grid.height()) player = grid.cell(x, y);
		focus = player;
	}

	// The pen under the cursor, and where the wall would go.
	PenCut aimed() const
	{
		int x = grid.x(player), y = grid.y(player);
		for (int i = 0; i < int(pens.size()); i++) {
			const Pen4 &p = pens[i];
			if (x >= p.x && x < p.x + p.w && y >= p.y && y < p.y + p.h)
				return { i, vertical, vertical ? x - p.x + 1 : y - p.y + 1 };
		}
		return { 0, vertical, 0 };
	}

	void act() override
	{
		if (result != Playing) return;
		PenCut c = aimed();
		if (!legalCut(pens[c.pen], c.vertical, c.at)) {
			status = "A wall must cross a pen and leave two unequal parts.";
			return;
		}
		build(c);
		std::vector<PenCut> all = cutsOf(pens);
		if (all.empty()) {
			result = Won;
			status = "The rival has nowhere to build.";
			return;
		}
		PenCut reply;
		if (careless || !winningCut(reply)) reply = all[rng.below(int(all.size()))];
		build(reply);
		if (cutsOf(pens).empty()) {
			result = Lost;
			status = "You have nowhere to build.";
			return;
		}
		describe();
	}

protected:
	void draw(Frame &f) override
	{
		for (const Pen4 &p : pens) {
			bool done = true;
			for (int a = 1; a < std::max(p.w, p.h); a++)
				if (legalCut(p, true, a) || legalCut(p, false, a)) done = false;
			if (done)
				for (int y = p.y; y < p.y + p.h; y++)
					for (int x = p.x; x < p.x + p.w; x++) f.floor[grid.cell(x, y)] = Seen;
			if (overlay)
				f.mark(Text, p.x + (p.w - 1) / 2.0f, p.y + (p.h - 1) / 2.0f, float(values.of(p.w, p.h)));
		}
		if (result == Playing) {
			PenCut c = aimed();
			const Pen4 &p = pens[c.pen];
			if (legalCut(p, c.vertical, c.at)) {
				if (c.vertical)
					f.mark(Line, p.x + c.at - 0.5f, p.y - 0.5f, p.x + c.at - 0.5f, p.y + p.h - 0.5f);
				else
					f.mark(Line, p.x - 0.5f, p.y + c.at - 0.5f, p.x + p.w - 0.5f, p.y + c.at - 0.5f);
			}
		}
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	void build(const PenCut &c)
	{
		const Pen4 p = pens[c.pen];
		if (c.vertical)
			for (int y = p.y; y < p.y + p.h; y++) grid.setWall(grid.cell(p.x + c.at - 1, y), East, true);
		else
			for (int x = p.x; x < p.x + p.w; x++) grid.setWall(grid.cell(x, p.y + c.at - 1), North, true);
		split(pens, c);
	}

	void describe()
	{
		status = std::to_string(pens.size()) + " pens. " + (careless ? "Careless" : "Perfect") + " rival.";
		if (overlay) status += " The numbers add, without carrying, to " + std::to_string(sum()) + ".";
	}
};

}
