// Tug of War: two robots push the same blocks in opposite directions. The rival
// looks ahead with alpha-beta search and remembers positions it has seen.
#pragma once
#include "game.hpp"

namespace arcade {

// ANCHOR: arena
// Side 0 scores when a block reaches the top row, side 1 the bottom row,
// whoever pushed it there.
struct Arena {
	Grid grid;
	std::vector<uint8_t> block;
	int pos[2], score[2] = { 0, 0 };
	int turn = 0, need;
	uint64_t hash = 0;

	// What make() changed, so that it can be taken back.
	struct Undo {
		int from = -1, was = -1, now = -1;   // the robot's cell, and the block's
		int scorer = -1;
	};

	Arena(int w, int h) : grid(w, h), block(grid.size(), 0)
	{
		w = grid.width();
		h = grid.height();
		pos[0] = grid.cell(w / 2 - 1, 1);
		pos[1] = grid.cell(w - w / 2, h - 2);
		// Two rows, each the other turned half round, so that neither side is favoured.
		for (int x = 1; x < w - 1; x += 2) {
			block[grid.cell(x, h / 2 - 1)] = 1;
			block[grid.cell(w - 1 - x, h - h / 2)] = 1;
		}
		need = (w - 1) / 2 + 1;
		Rng keys(0x7u + uint32_t(grid.size()));
		auto draw = [&]() { uint64_t a = keys.next(); return a << 32 | keys.next(); };
		zobrist.resize(size_t(grid.size()) * 3);
		for (uint64_t &z : zobrist) z = draw();
		sideKey = draw();
		for (int s = 0; s < 2; s++)
			for (uint64_t &z : scoreKey[s]) z = draw();
		for (int c = 0; c < grid.size(); c++)
			if (block[c]) hash ^= zobrist[size_t(c) * 3];
		for (int s = 0; s < 2; s++) hash ^= zobrist[size_t(pos[s]) * 3 + 1 + s];
	}

	bool legal(Dir d) const
	{
		int to = grid.step(pos[turn], d);
		if (to < 0 || to == pos[turn ^ 1]) return false;
		if (!block[to]) return true;
		int past = grid.step(to, d);
		return past >= 0 && !block[past] && past != pos[turn ^ 1];
	}

	// NoDir passes, which is only for a robot that cannot move.
	Undo make(Dir d)
	{
		Undo u;
		u.from = pos[turn];
		if (d != NoDir) {
			int to = grid.step(u.from, d);
			if (block[to]) {
				u.was = to;
				u.now = grid.step(to, d);
				flip(u.was);
				int y = grid.y(u.now);
				if (y == grid.height() - 1 || y == 0) {
					u.scorer = y ? 0 : 1;
					hash ^= scoreKey[u.scorer][score[u.scorer]] ^ scoreKey[u.scorer][score[u.scorer] + 1];
					score[u.scorer]++;
				} else {
					flip(u.now);
				}
			}
			move(turn, to);
		}
		turn ^= 1;
		hash ^= sideKey;
		return u;
	}

	void unmake(const Undo &u)
	{
		turn ^= 1;
		hash ^= sideKey;
		move(turn, u.from);
		if (u.was < 0) return;
		flip(u.was);
		if (u.scorer >= 0) {
			score[u.scorer]--;
			hash ^= scoreKey[u.scorer][score[u.scorer]] ^ scoreKey[u.scorer][score[u.scorer] + 1];
		} else {
			flip(u.now);
		}
	}
	// ANCHOR_END: arena

	// How much nearer the blocks lie to the top row than to the bottom one,
	// those near either end counting for much more.
	int advance() const
	{
		int h = grid.height(), sum = 0;
		for (int c = 0; c < grid.size(); c++) {
			if (!block[c]) continue;
			int up = grid.y(c), down = h - 1 - up;
			sum += (up * up * up - down * down * down) * 200 / (h * h * h);
		}
		return sum;
	}

	int moves(Dir out[4]) const
	{
		int n = 0;
		for (int d = 0; d < 4; d++)
			if (legal(Dir(d))) out[n++] = Dir(d);
		return n;
	}

private:
	std::vector<uint64_t> zobrist;
	uint64_t sideKey = 0, scoreKey[2][160];

	void flip(int c)
	{
		block[c] ^= 1;
		hash ^= zobrist[size_t(c) * 3];
	}
	void move(int side, int to)
	{
		hash ^= zobrist[size_t(pos[side]) * 3 + 1 + side] ^ zobrist[size_t(to) * 3 + 1 + side];
		pos[side] = to;
	}
};

class AlphaBeta {
public:
	static constexpr int Win = 1000000;
	bool prune = true, remember = true;
	long visited = 0;

	AlphaBeta() : table(1 << 16) {}

	// The worth of the position to the side to move, looking depth moves ahead.
	// The best move is left in *choice.
	int search(Arena &a, int depth, Dir *choice = nullptr)
	{
		visited = 0;
		if (remember) std::fill(table.begin(), table.end(), Entry());
		Dir best = NoDir;
		int value = 0;
		// Shallow searches first: their best moves are tried first next time.
		for (int d = remember ? 1 : depth; d <= depth; d++) value = negamax(a, d, -2 * Win, 2 * Win, &best);
		if (choice) *choice = best;
		return value;
	}

	// ANCHOR: negamax
	int negamax(Arena &a, int depth, int alpha, int beta, Dir *choice)
	{
		visited++;
		if (a.score[a.turn ^ 1] >= a.need) return -Win - depth;   // sooner is worse
		if (a.score[a.turn] >= a.need) return Win + depth;
		if (!depth) return evaluate(a);

		Entry &seen = table[a.hash & (table.size() - 1)];
		Dir first = NoDir;
		if (remember && seen.key == a.hash) {
			first = Dir(seen.move);
			// Only a result for this very depth may stand in for a search.
			if (!choice && seen.depth == depth) {
				if (seen.bound == Exact) return seen.value;
				if (seen.bound == Lower && seen.value >= beta) return seen.value;
				if (seen.bound == Upper && seen.value <= alpha) return seen.value;
			}
		}

		Dir options[4];
		int n = a.moves(options);
		if (!n) options[n++] = NoDir;
		for (int i = 1; i < n; i++)
			if (options[i] == first) std::swap(options[i], options[0]);

		int best = -2 * Win, floor = alpha;
		Dir move = options[0];
		for (int i = 0; i < n; i++) {
			Arena::Undo u = a.make(options[i]);
			int v = -negamax(a, depth - 1, -beta, -alpha, nullptr);
			a.unmake(u);
			if (v > best) {
				best = v;
				move = options[i];
			}
			if (!prune) continue;
			alpha = std::max(alpha, v);
			if (alpha >= beta) break;   // the other side will not allow this line
		}

		if (remember) {
			Bound bound = prune && best >= beta ? Lower : prune && best <= floor ? Upper : Exact;
			seen = Entry{ a.hash, best, int16_t(depth), int8_t(bound), int8_t(move) };
		}
		if (choice) *choice = move;
		return best;
	}
	// ANCHOR_END: negamax

	// ANCHOR: evaluate
	// Blocks scored, then how near each block is to either end, then how near
	// each robot is to a block it could push its way.
	static int evaluate(const Arena &a)
	{
		const Grid &g = a.grid;
		int h = g.height(), sum = 1000 * (a.score[0] - a.score[1]) + a.advance();
		int near[2] = { g.width() + h, g.width() + h };
		for (int c = 0; c < g.size(); c++) {
			if (!a.block[c]) continue;
			for (int s = 0; s < 2; s++) {
				int behind = c + (s ? g.width() : -g.width());   // blocks are never in an end row
				near[s] = std::min(near[s], g.manhattan(a.pos[s], behind));
			}
		}
		sum += 3 * (near[1] - near[0]);
		return a.turn ? -sum : sum;
	}
	// ANCHOR_END: evaluate

private:
	enum Bound { Exact, Lower, Upper };
	struct Entry {
		uint64_t key;
		int value;
		int16_t depth;
		int8_t bound, move;
	};
	std::vector<Entry> table;
};

class TugOfWar : public Game {
public:
	static constexpr int MaxSide = 16;
	int depth = 3;   // how far ahead the rival looks
	static constexpr int Deep = 9;   // and how far the analysis shown to you does
	Arena arena;
	AlphaBeta rival;
	int turns;

	TugOfWar(int size, uint32_t seed)
	    : Game(std::min(size, MaxSide), std::min(size, MaxSide), seed), arena(grid.width(), grid.height()),
	      turns(12 * grid.width())
	{
		focus = arena.pos[0];
		describe();
	}

	// F: the analysis with and without the table of positions.
	void mode() override
	{
		study.remember = !study.remember;
		analysed = 0;
	}

	void tick(Dir key) override
	{
		if (result != Playing || key == NoDir || !arena.legal(key)) return;
		arena.make(key);
		turns--;
		// The rival replies, and goes on replying while you cannot move at all.
		Dir options[4];
		do {
			if (decided()) return;
			Dir reply = NoDir;
			rival.search(arena, depth, &reply);
			arena.make(reply);
		} while (!arena.moves(options) && (turns-- > 0) && (arena.make(NoDir), true));
		focus = arena.pos[0];
		if (decided()) return;
		describe();
	}

protected:
	void draw(Frame &f) override
	{
		int w = grid.width(), h = grid.height();
		for (int x = 0; x < w; x++) {
			f.floor[grid.cell(x, h - 1)] = YourFence;   // your goal
			f.floor[grid.cell(x, 0)] = RivalFence;      // the rival's
		}
		for (int c = 0; c < grid.size(); c++)
			if (arena.block[c]) f.floor[c] = Barricade;
		if (overlay && result == Playing) {
			analyse();
			for (int i = 0; i < 4; i++)
				if (arena.legal(Dir(i))) {
					int to = grid.step(arena.pos[0], Dir(i));
					f.mark(Text, cx(to), cy(to), float(worth[i]));
				}
		}
		describe();
		f.sprite(cx(arena.pos[1]), cy(arena.pos[1]), Red, NoDir);
		f.sprite(cx(arena.pos[0]), cy(arena.pos[0]), Yellow, NoDir);
	}

private:
	AlphaBeta study;
	uint64_t analysed = 0;   // the position that worth[] belongs to
	long searched = 0;
	int worth[4] = {};

	// What each of your moves is worth, looking much further than the rival does.
	// The page draws several times a second, so each position is done once.
	void analyse()
	{
		if (analysed == arena.hash) return;
		analysed = arena.hash;
		searched = 0;
		for (int i = 0; i < 4; i++) {
			if (!arena.legal(Dir(i))) continue;
			Arena::Undo u = arena.make(Dir(i));
			worth[i] = -study.search(arena, Deep - 1);
			searched += study.visited;
			arena.unmake(u);
		}
	}

	bool decided()
	{
		if (arena.score[0] >= arena.need) result = Won;
		else if (arena.score[1] >= arena.need) result = Lost;
		// Out of turns: the score decides, and if it is level, the ground gained.
		else if (turns <= 0) result = 1000 * (arena.score[0] - arena.score[1]) + arena.advance() > 0 ? Won : Lost;
		if (result != Playing) describe();
		return result != Playing;
	}

	void describe()
	{
		status = "You " + std::to_string(arena.score[0]) + ", rival " + std::to_string(arena.score[1]) + ", first to " +
		         std::to_string(arena.need) + ". " + std::to_string(std::max(0, turns)) + " turns.";
		if (overlay && result == Playing)
			status += " Looking " + std::to_string(Deep) + " ahead: " + std::to_string(searched) +
			          (study.remember ? " positions with the table." : " positions without it.");
	}
};

}
