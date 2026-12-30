// Air in the rooms of a house, and the smoke that it carries: a fluid on the
// grid, with each velocity kept on the side of a cell that it crosses.
#pragma once
#include <cmath>
#include "grid.hpp"

namespace arcade {

class Air {
public:
	static constexpr double Keep = 0.8;   // of its speed, from one step to the next
	static constexpr double Gap = 0.02;   // what gets by a shut door or window

	struct Window {
		int cell;
		Dir side;
		double outside;   // the pressure of the wind there
		double k;         // how freely it passes: 1 open, Gap shut
		double q;         // the flow outwards
		double carried;   // the speed outwards, before the pressure is applied
	};

	int w, h;
	// How freely each side passes, and the flow across it: [0] east, [1] north.
	std::vector<double> k[2], q[2];
	std::vector<double> p, smoke;
	std::vector<Window> windows;
	int fire = 0;
	double heat = 0.4;     // the volume of smoke that the fire makes in a step
	int limit = 200;       // the most iterations the pressure solve may take
	int used = 0;          // and how many it last took
	double escaped = 0;    // smoke that has left by the windows

	Air(int width, int height)
	    : w(width), h(height), p(size_t(width) * height, 0), smoke(size_t(width) * height, 0)
	{
		for (int i = 0; i < 2; i++) {
			k[i].assign(p.size(), 0);
			q[i].assign(p.size(), 0);
		}
	}

	void step()
	{
		carry();
		project();
		transport();
	}

	// What leaves each cell, less what is made there: nothing, if the flow is right.
	double error() const
	{
		std::vector<double> out(p.size(), 0);
		outflow(out);
		out[fire] -= heat;
		double most = 0;
		for (double e : out) most = std::max(most, std::fabs(e));
		return most;
	}

	// The velocity in the middle of a cell.
	void velocity(int c, double &x, double &y) const
	{
		x = (q[0][c] + (c % w ? q[0][c - 1] : 0)) / 2;
		y = (q[1][c] + (c >= w ? q[1][c - w] : 0)) / 2;
		for (const Window &o : windows)
			if (o.cell == c) {
				if (o.side == East) x += o.q / 2;
				if (o.side == West) x -= o.q / 2;
				if (o.side == North) y += o.q / 2;
				if (o.side == South) y -= o.q / 2;
			}
	}

private:
	std::vector<double> next, r, z, d, ad, diagonal;

	// ANCHOR: advect
	// Moving air carries its own speed along. Look back to where the air now at
	// a side came from, and take the speed there. A wall stops the look.
	void carry()
	{
		for (int axis = 0; axis < 2; axis++) {
			next.assign(p.size(), 0);
			for (int c = 0; c < int(p.size()); c++) {
				if (k[axis][c] == 0) continue;
				double vx, vy;
				velocity(c, vx, vy);
				(axis ? vy : vx) = q[axis][c];
				int x = c % w, y = c / w;
				double bx = std::max(0.0, std::min(x - vx, w - 1.0)), by = std::max(0.0, std::min(y - vy, h - 1.0));
				int x0 = std::min(int(bx), w - 2), y0 = std::min(int(by), h - 2);
				double fx = bx - x0, fy = by - y0, sum = 0, weight = 0;
				for (int j = 0; j < 2; j++)
					for (int i = 0; i < 2; i++) {
						int s = (y0 + j) * w + x0 + i;
						if (k[axis][s] < 1) continue;
						double share = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
						sum += share * q[axis][s];
						weight += share;
					}
				next[c] = Keep * (k[axis][c] == 1 && weight > 0.5 ? sum / weight : q[axis][c]);
			}
			q[axis].swap(next);
		}
		for (Window &o : windows) o.carried = Keep * o.q;
	}
	// ANCHOR_END: advect

	void outflow(std::vector<double> &out) const
	{
		for (int c = 0; c < int(p.size()); c++) {
			if (k[0][c] > 0) {
				out[c] += q[0][c];
				out[c + 1] -= q[0][c];
			}
			if (k[1][c] > 0) {
				out[c] += q[1][c];
				out[c + w] -= q[1][c];
			}
		}
		for (const Window &o : windows) out[o.cell] += o.q;
	}

	// The pressures' part of what leaves each cell.
	void apply(const std::vector<double> &v, std::vector<double> &out) const
	{
		out.assign(v.size(), 0);
		for (int axis = 0; axis < 2; axis++) {
			int far = axis ? w : 1;
			for (int c = 0; c < int(v.size()); c++) {
				if (k[axis][c] == 0) continue;
				double f = k[axis][c] * (v[c] - v[c + far]);
				out[c] += f;
				out[c + far] -= f;
			}
		}
		for (const Window &o : windows) out[o.cell] += o.k * v[o.cell];
	}

	// ANCHOR: project
	// Air is not squeezed: what flows into a cell flows out again. Find the
	// pressures whose pushes make it so, by conjugate gradients, starting from
	// the pressures of the step before.
	void project()
	{
		int n = int(p.size());
		// The flows as carried, and how far each cell is out of balance.
		for (int axis = 0; axis < 2; axis++)
			for (int c = 0; c < n; c++) q[axis][c] *= k[axis][c];
		for (Window &o : windows) o.q = o.k * o.carried;
		std::vector<double> b(n, 0);
		outflow(b);
		for (double &e : b) e = -e;
		b[fire] += heat;
		diagonal.assign(n, 1e-12);
		for (int axis = 0; axis < 2; axis++)
			for (int c = 0; c < n; c++)
				if (k[axis][c] > 0) {
					diagonal[c] += k[axis][c];
					diagonal[c + (axis ? w : 1)] += k[axis][c];
				}
		for (const Window &o : windows) {
			diagonal[o.cell] += o.k;
			b[o.cell] += o.k * o.outside;
		}

		apply(p, ad);
		r.resize(n);
		z.resize(n);
		double rz = 0;
		for (int c = 0; c < n; c++) {
			r[c] = b[c] - ad[c];
			z[c] = r[c] / diagonal[c];
			rz += r[c] * z[c];
		}
		d = z;
		for (used = 0; used < limit; used++) {
			double most = 0;
			for (double e : r) most = std::max(most, std::fabs(e));
			if (most < 1e-4) break;
			apply(d, ad);
			double dad = 0;
			for (int c = 0; c < n; c++) dad += d[c] * ad[c];
			double alpha = rz / dad, newer = 0;
			for (int c = 0; c < n; c++) {
				p[c] += alpha * d[c];
				r[c] -= alpha * ad[c];
				z[c] = r[c] / diagonal[c];
				newer += r[c] * z[c];
			}
			for (int c = 0; c < n; c++) d[c] = z[c] + newer / rz * d[c];
			rz = newer;
		}
		for (int axis = 0; axis < 2; axis++)
			for (int c = 0; c < n; c++)
				if (k[axis][c] > 0) q[axis][c] += k[axis][c] * (p[c] - p[c + (axis ? w : 1)]);
		for (Window &o : windows) o.q += o.k * (p[o.cell] - o.outside);
	}
	// ANCHOR_END: project

	// ANCHOR: smoke
	// Smoke goes where the air goes: each flow takes with it what is in the cell
	// that it leaves, so that none is made or lost on the way. In small steps,
	// so that no cell is emptied more than once over.
	void transport()
	{
		std::vector<double> leaving(p.size(), 0);
		for (int axis = 0; axis < 2; axis++)
			for (int c = 0; c < int(p.size()); c++)
				if (k[axis][c] > 0) leaving[q[axis][c] > 0 ? c : c + (axis ? w : 1)] += std::fabs(q[axis][c]);
		for (const Window &o : windows)
			if (o.q > 0) leaving[o.cell] += o.q;
		double most = heat;
		for (double v : leaving) most = std::max(most, v);
		int parts = int(most / 0.5) + 1;
		for (int part = 0; part < parts; part++) {
			next = smoke;
			for (int axis = 0; axis < 2; axis++) {
				int far = axis ? w : 1;
				for (int c = 0; c < int(p.size()); c++) {
					if (k[axis][c] == 0) continue;
					double f = q[axis][c] * smoke[q[axis][c] > 0 ? c : c + far];
					f += 0.01 * k[axis][c] * (smoke[c] - smoke[c + far]);   // and it spreads a little
					next[c] -= f / parts;
					next[c + far] += f / parts;
				}
			}
			for (const Window &o : windows) {
				if (o.q <= 0) continue;   // what comes in is clean
				double f = o.q * smoke[o.cell] / parts;
				next[o.cell] -= f;
				escaped += f;
			}
			next[fire] += heat / parts;
			for (double &v : next) v = std::max(0.0, std::min(v, 1.0));
			smoke.swap(next);
		}
	}
	// ANCHOR_END: smoke
};

}
