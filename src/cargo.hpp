// Cargo: fit odd-shaped crates into a truck so that no space is left. Dancing
// links tells you when that can no longer be done.
#pragma once
#include "game.hpp"

namespace arcade {

// ANCHOR: links
// Exact cover: choose rows of a table of noughts and ones so that every column
// has a one in exactly one chosen row. Only the ones are stored, each linked to
// its neighbours across and down.
class ExactCover {
public:
	long visited = 0;
	bool smallest = true;   // branch on the column with the fewest rows

	explicit ExactCover(int columns)
	{
		for (int i = 0; i <= columns; i++)
			nodes.push_back({ i ? i - 1 : columns, i == columns ? 0 : i + 1, i, i, i, -1 });
		size.assign(columns + 1, 0);
	}

	void add(int row, const std::vector<int> &columns)
	{
		int first = int(nodes.size());
		for (size_t i = 0; i < columns.size(); i++) {
			int c = columns[i] + 1, me = int(nodes.size());
			int left = i ? me - 1 : me + int(columns.size()) - 1;
			int right = i + 1 < columns.size() ? me + 1 : first;
			nodes.push_back({ left, right, nodes[c].up, c, c, row });
			nodes[nodes[c].up].down = me;
			nodes[c].up = me;
			size[c]++;
		}
	}
	// ANCHOR_END: links

	// The number of answers, counting no further than limit and trying no more
	// than budget rows. The rows of the first answer found go to *answer.
	long solve(long limit, long budget, std::vector<int> *answer = nullptr)
	{
		visited = 0;
		out = answer;
		found = 0;
		most = budget;
		stack.clear();
		search(limit);
		return found;
	}
	bool gaveUp() const { return visited > most; }

private:
	struct Node {
		int left, right, up, down, column, row;
	};
	std::vector<Node> nodes;
	std::vector<int> size, stack;
	std::vector<int> *out = nullptr;
	long found = 0, most = 0;

	// ANCHOR: cover
	// Take a column out, and with it every row that has a one there.
	void cover(int c)
	{
		nodes[nodes[c].right].left = nodes[c].left;
		nodes[nodes[c].left].right = nodes[c].right;
		for (int i = nodes[c].down; i != c; i = nodes[i].down)
			for (int j = nodes[i].right; j != i; j = nodes[j].right) {
				nodes[nodes[j].down].up = nodes[j].up;
				nodes[nodes[j].up].down = nodes[j].down;
				size[nodes[j].column]--;
			}
	}
	// A node taken out still points at its old neighbours, so it can put itself
	// back. Doing it in the reverse order restores the table exactly.
	void uncover(int c)
	{
		for (int i = nodes[c].up; i != c; i = nodes[i].up)
			for (int j = nodes[i].left; j != i; j = nodes[j].left) {
				size[nodes[j].column]++;
				nodes[nodes[j].down].up = j;
				nodes[nodes[j].up].down = j;
			}
		nodes[nodes[c].right].left = c;
		nodes[nodes[c].left].right = c;
	}
	// ANCHOR_END: cover

	// ANCHOR: search
	void search(long limit)
	{
		if (nodes[0].right == 0) {   // every column covered
			if (!found++ && out) *out = stack;
			return;
		}
		int c = nodes[0].right;
		if (smallest)
			for (int i = nodes[c].right; i != 0; i = nodes[i].right)
				if (size[i] < size[c]) c = i;
		if (!size[c]) return;
		cover(c);
		for (int r = nodes[c].down; r != c && found < limit; r = nodes[r].down) {
			if (++visited > most) break;
			stack.push_back(nodes[r].row);
			for (int j = nodes[r].right; j != r; j = nodes[j].right) cover(nodes[j].column);
			search(limit);
			for (int j = nodes[r].left; j != r; j = nodes[j].left) uncover(nodes[j].column);
			stack.pop_back();
		}
		uncover(c);
	}
	// ANCHOR_END: search
};

typedef std::vector<std::pair<int, int> > Shape;   // cells from the lower left corner

inline Shape settle(Shape s)
{
	int x = 1 << 20, y = 1 << 20;
	for (auto &c : s) {
		x = std::min(x, c.first);
		y = std::min(y, c.second);
	}
	for (auto &c : s) {
		c.first -= x;
		c.second -= y;
	}
	std::sort(s.begin(), s.end());
	return s;
}
// A quarter turn.
inline Shape turned(Shape s)
{
	for (auto &c : s) c = { c.second, -c.first };
	return settle(s);
}

class Cargo : public Game {
public:
	static constexpr long Budget = 200000;
	struct Crate {
		Shape shape;       // as it is turned now
		int at = -1;       // the cell of its lower left corner, or -1 if not loaded
		int turns = 0;
	};
	std::vector<Crate> crates;
	int held = 0, cx0 = 0, cy0 = 0;
	bool finishable = true, unknown = false;
	std::vector<int> plan;   // for each crate not loaded, where it could go
	std::vector<Shape> planShape;
	long visited = 0;
	bool heuristic = true;

	Cargo(int size, uint32_t seed)
	    : Game(size >= 24 ? 10 : size >= 16 ? 8 : 6, size >= 24 ? 8 : size >= 16 ? 6 : 5, seed)
	{
		while (!cut()) {}
		// Turned at random, so that the way they were cut is not given away.
		for (Crate &c : crates)
			for (int t = rng.below(4); t > 0; t--) c.shape = turned(c.shape);
		judge();
		describe();
	}

	void mode() override
	{
		heuristic = !heuristic;
		judge();
		describe();
	}

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir) return;
		cx0 += (key == East) - (key == West);
		cy0 += (key == North) - (key == South);
		keepInside();
		describe();
	}

	// Set the crate down, or take up the one that is in its way.
	void act() override
	{
		if (result != Playing) return;
		std::vector<int> owner = owners();
		for (auto &p : crates[held].shape) {
			int o = owner[grid.cell(cx0 + p.first, cy0 + p.second)];
			if (o < 0) continue;
			Crate &c = crates[o];
			held = o;
			cx0 = grid.x(c.at);
			cy0 = grid.y(c.at);
			c.at = -1;
			judge();
			describe();
			return;
		}
		crates[held].at = grid.cell(cx0, cy0);
		if (!next()) result = Won;
		else judge();
		describe();
	}

	// Turn the crate; after a full circle, take the next one.
	void rotate() override
	{
		if (result != Playing) return;
		Crate &c = crates[held];
		c.shape = turned(c.shape);
		if (++c.turns == 4) {
			c.turns = 0;
			next();
		}
		keepInside();
		judge();
		describe();
	}

	// The crate on each cell, or -1.
	std::vector<int> owners() const
	{
		std::vector<int> owner(grid.size(), -1);
		for (size_t i = 0; i < crates.size(); i++) {
			if (crates[i].at < 0) continue;
			for (auto &p : crates[i].shape)
				owner[grid.cell(grid.x(crates[i].at) + p.first, grid.y(crates[i].at) + p.second)] = int(i);
		}
		return owner;
	}

	// ANCHOR: load
	// A column for each empty cell and each crate still to be loaded; a row for
	// each way that such a crate can lie there.
	void judge()
	{
		std::vector<int> owner = owners(), column(grid.size(), -1), spare;
		int columns = 0;
		for (int c = 0; c < grid.size(); c++)
			if (owner[c] < 0) column[c] = columns++;
		for (size_t i = 0; i < crates.size(); i++)
			if (crates[i].at < 0) spare.push_back(int(i));
		ExactCover table(columns + int(spare.size()));
		table.smallest = heuristic;

		struct Way {
			int crate, at;
			Shape shape;
		};
		std::vector<Way> ways;
		for (size_t k = 0; k < spare.size(); k++) {
			Shape shape = crates[spare[k]].shape;
			std::vector<Shape> done;
			for (int t = 0; t < 4; t++, shape = turned(shape)) {
				if (std::find(done.begin(), done.end(), shape) != done.end()) continue;
				done.push_back(shape);
				for (int at = 0; at < grid.size(); at++) {
					std::vector<int> used;
					for (auto &p : shape) {
						int x = grid.x(at) + p.first, y = grid.y(at) + p.second;
						if (x >= grid.width() || y >= grid.height() || owner[grid.cell(x, y)] >= 0) break;
						used.push_back(column[grid.cell(x, y)]);
					}
					if (used.size() != shape.size()) continue;
					used.push_back(columns + int(k));
					table.add(int(ways.size()), used);
					ways.push_back({ spare[k], at, shape });
				}
			}
		}
		std::vector<int> answer;
		long answers = table.solve(1, Budget, &answer);
		visited = table.visited;
		unknown = !answers && table.gaveUp();
		finishable = answers > 0;
		plan.assign(crates.size(), -1);
		planShape.assign(crates.size(), Shape());
		for (int row : answer) {
			plan[ways[row].crate] = ways[row].at;
			planShape[ways[row].crate] = ways[row].shape;
		}
	}
	// ANCHOR_END: load

protected:
	void draw(Frame &f) override
	{
		std::vector<int> owner = owners();
		for (int c = 0; c < grid.size(); c++) {
			if (owner[c] < 0) continue;
			f.floor[c] = uint8_t(Crate0 + owner[c] % 6);
			// A wall round each crate, to tell it from its neighbours.
			for (Dir d : { East, North }) {
				int n = grid.step(c, d);
				if (n >= 0 && owner[n] != owner[c]) f.walls[c] |= 1 << d;
			}
			for (Dir d : { West, South }) {
				int n = grid.step(c, d);
				if (n >= 0 && owner[n] != owner[c]) f.walls[c] |= 1 << d;
			}
		}
		if (result != Playing) return;
		if (overlay && finishable && plan[held] >= 0)
			for (auto &p : planShape[held])
				f.mark(Ring, float(grid.x(plan[held]) + p.first), float(grid.y(plan[held]) + p.second), 0.45f);
		for (auto &p : crates[held].shape) f.mark(Dot, float(cx0 + p.first), float(cy0 + p.second), 0.3f);
	}

private:
	// Cut the empty truck into pieces of three to five cells. That they came out
	// of it is the proof that they go back.
	bool cut()
	{
		crates.clear();
		std::vector<uint8_t> used(grid.size(), 0);
		for (int start = 0; start < grid.size(); start++) {
			if (used[start]) continue;
			std::vector<int> piece = { start };
			used[start] = 1;
			int want = 3 + rng.below(3);
			while (int(piece.size()) < want) {
				std::vector<int> edge;
				for (int c : piece)
					for (int d = 0; d < 4; d++) {
						int n = grid.step(c, Dir(d));
						if (n >= 0 && !used[n]) edge.push_back(n);
					}
				if (edge.empty()) break;
				int pick = edge[rng.below(int(edge.size()))];
				used[pick] = 1;
				piece.push_back(pick);
			}
			if (piece.size() < 3) return false;
			Shape s;
			for (int c : piece) s.push_back({ grid.x(c), grid.y(c) });
			crates.push_back({ settle(s) });
		}
		return true;
	}

	bool next()
	{
		for (size_t i = 1; i <= crates.size(); i++) {
			int k = int((held + i) % crates.size());
			if (crates[k].at < 0) {
				held = k;
				keepInside();
				return true;
			}
		}
		return false;
	}

	void keepInside()
	{
		int w = 0, h = 0;
		for (auto &p : crates[held].shape) {
			w = std::max(w, p.first);
			h = std::max(h, p.second);
		}
		cx0 = std::max(0, std::min(cx0, grid.width() - 1 - w));
		cy0 = std::max(0, std::min(cy0, grid.height() - 1 - h));
		focus = grid.cell(cx0, cy0);
	}

	void describe()
	{
		if (result == Won) {
			status = "The truck is full.";
			return;
		}
		int left = 0;
		for (const Crate &c : crates) left += c.at < 0;
		status = std::to_string(left) + " crates to load. " +
		         (unknown ? "Too hard to tell whether they will all fit."
		                  : finishable ? "They can still all fit." : "They can NO LONGER all fit: take one out.") +
		         " " + std::to_string(visited) + (heuristic ? " rows tried." : " rows tried, columns in order.");
	}
};

}
