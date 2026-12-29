// Monte Carlo tree search (UCT) for a two-player fencing game.
#pragma once
#include <cmath>
#include "grid.hpp"

namespace arcade {

// ANCHOR: state
// Both players fence off every cell they enter. Whoever cannot move on their
// own turn has lost.
struct Turf {
	Grid grid;
	std::vector<uint8_t> owner;   // 0 free, 1 and 2 the players
	int pos[2];
	int turn = 0;

	Turf(int w, int h) : grid(w, h), owner(grid.size(), 0)
	{
		pos[0] = grid.cell(grid.width() / 4, grid.height() / 2);
		pos[1] = grid.cell(grid.width() - 1 - grid.width() / 4, grid.height() / 2);
		owner[pos[0]] = 1;
		owner[pos[1]] = 2;
	}

	int target(Dir d) const
	{
		int n = grid.step(pos[turn], d);
		return n >= 0 && !owner[n] ? n : -1;
	}
	int moves(Dir out[4]) const
	{
		int count = 0;
		for (int d = 0; d < 4; d++)
			if (target(Dir(d)) >= 0) out[count++] = Dir(d);
		return count;
	}
	void play(Dir d)
	{
		int n = target(d);
		owner[n] = uint8_t(turn + 1);
		pos[turn] = n;
		turn ^= 1;
	}
	void undo(int previous)
	{
		turn ^= 1;
		owner[pos[turn]] = 0;
		pos[turn] = previous;
	}
};
// ANCHOR_END: state

class Mcts {
public:
	int visits[4] = { 0, 0, 0, 0 };   // of the root's moves, for the overlay

	// ANCHOR: voronoi
	// The share of nearby free cells that `player` reaches before the other.
	// The search stops after `limit` cells, so a large board costs no more.
	double territory(const Turf &t, int player, int limit)
	{
		if (int(seen.size()) != t.grid.size()) seen.assign(t.grid.size(), 0);
		queue.clear();
		// The side to move goes first, and so wins the ties.
		for (int i = 0; i < 2; i++) {
			int who = t.turn ^ i;
			queue.push_back(t.pos[who]);
			seen[t.pos[who]] = uint8_t(who + 1);
		}
		int count[2] = { 0, 0 };
		for (size_t head = 0; head < queue.size() && int(queue.size()) < limit; head++) {
			int c = queue[head];
			for (int d = 0; d < 4; d++) {
				int n = t.grid.step(c, Dir(d));
				if (n < 0 || t.owner[n] || seen[n]) continue;
				seen[n] = seen[c];
				count[seen[n] - 1]++;
				queue.push_back(n);
			}
		}
		for (int c : queue) seen[c] = 0;
		int total = count[0] + count[1];
		return total ? double(count[player]) / total : 0.5;
	}
	// ANCHOR_END: voronoi

	// ANCHOR: uct
	Dir choose(Turf &t, int iterations, Rng &rng)
	{
		nodes.assign(1, Node());
		Dir options[4];
		std::vector<int> undo;
		for (int it = 0; it < iterations; it++) {
			int node = 0;
			undo.clear();
			// 1. Selection: follow the best upper bound while every move has a child.
			// 2. Expansion: add one child that is missing.
			while (true) {
				int count = t.moves(options);
				if (!count) break;
				int missing[4], m = 0;
				for (int i = 0; i < count; i++)
					if (!nodes[node].child[options[i]]) missing[m++] = options[i];
				Dir d = m ? Dir(missing[rng.below(m)]) : best(node, options, count);
				undo.push_back(t.pos[t.turn]);
				t.play(d);
				if (m) {
					int child = int(nodes.size());
					nodes.push_back(Node());
					nodes[child].parent = node;
					nodes[node].child[d] = child;
					node = child;
					break;
				}
				node = nodes[node].child[d];
			}
			// 3. Simulation: random moves, then a territory count if nobody is stuck.
			int leafMover = t.turn ^ 1;
			double win = -1;   // for leafMover
			for (int ply = 0; ply < 24; ply++) {
				int count = t.moves(options);
				if (!count) {
					win = t.turn == leafMover ? 0 : 1;
					break;
				}
				undo.push_back(t.pos[t.turn]);
				t.play(options[rng.below(count)]);
			}
			if (win < 0) win = territory(t, leafMover, 600);
			while (!undo.empty()) {
				t.undo(undo.back());
				undo.pop_back();
			}
			// 4. Backpropagation: each level up belongs to the other player.
			for (; node >= 0; node = nodes[node].parent, win = 1 - win) {
				nodes[node].visits++;
				nodes[node].value += win;
			}
		}
		Dir move = NoDir;
		int most = -1;
		for (int d = 0; d < 4; d++) {
			int child = nodes[0].child[d];
			visits[d] = child ? nodes[child].visits : 0;
			if (child && visits[d] > most) {
				most = visits[d];
				move = Dir(d);
			}
		}
		return move;
	}
	// ANCHOR_END: uct

private:
	struct Node {
		int parent = -1;
		int child[4] = { 0, 0, 0, 0 };
		int visits = 0;
		double value = 0;   // wins for the player who moved into this node
	};
	std::vector<Node> nodes;
	std::vector<uint8_t> seen;
	std::vector<int> queue;

	Dir best(int node, const Dir *options, int count) const
	{
		double top = -1;
		Dir move = options[0];
		for (int i = 0; i < count; i++) {
			const Node &c = nodes[nodes[node].child[options[i]]];
			double score = c.value / c.visits + 0.9 * std::sqrt(std::log(double(nodes[node].visits)) / c.visits);
			if (score > top) {
				top = score;
				move = options[i];
			}
		}
		return move;
	}
};

}
