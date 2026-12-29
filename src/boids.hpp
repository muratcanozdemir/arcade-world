// Flocking after Reynolds, with a spatial hash to find neighbours.
#pragma once
#include <cmath>
#include "grid.hpp"

namespace arcade {

struct Boid {
	float x, y, vx, vy;
};

// ANCHOR: hash
// Buckets as wide as the sight radius, so that every neighbour of a boid is in
// its own bucket or one of the eight around it.
class SpatialHash {
public:
	float side = 1;
	int cols = 0, rows = 0;
	std::vector<int> head, next;

	void build(const std::vector<Boid> &boids, float width, float height, float radius)
	{
		side = radius;
		cols = int(width / side) + 1;
		rows = int(height / side) + 1;
		head.assign(size_t(cols) * rows, -1);
		next.assign(boids.size(), -1);
		for (size_t i = 0; i < boids.size(); i++) {
			int b = bucket(boids[i].x, boids[i].y);
			next[i] = head[b];
			head[b] = int(i);
		}
	}

	int bucket(float x, float y) const { return int(y / side) * cols + int(x / side); }

	template <class F> void near(float x, float y, F visit) const
	{
		int cx = int(x / side), cy = int(y / side);
		for (int j = std::max(0, cy - 1); j <= std::min(rows - 1, cy + 1); j++)
			for (int i = std::max(0, cx - 1); i <= std::min(cols - 1, cx + 1); i++)
				for (int b = head[j * cols + i]; b >= 0; b = next[b])
					visit(b);
	}
};
// ANCHOR_END: hash

struct Flock {
	static constexpr float Sight = 3, Personal = 1, Fear = 6, TopSpeed = 0.55f;
	std::vector<Boid> boids;
	SpatialHash hash;
	bool brute = false;
	long pairs = 0;   // pairs looked at in the last step

	// ANCHOR: flock
	void step(float width, float height, float dogX, float dogY)
	{
		hash.build(boids, width, height, Sight);
		std::vector<Boid> moved = boids;
		pairs = 0;
		for (size_t i = 0; i < boids.size(); i++) {
			const Boid &b = boids[i];
			float cx = 0, cy = 0, ax = 0, ay = 0, sx = 0, sy = 0;
			int seen = 0;
			auto look = [&](int j) {
				pairs++;
				if (j == int(i)) return;
				float dx = boids[j].x - b.x, dy = boids[j].y - b.y;
				float d2 = dx * dx + dy * dy;
				if (d2 > Sight * Sight) return;
				seen++;
				cx += dx; cy += dy;                       // cohesion
				ax += boids[j].vx; ay += boids[j].vy;     // alignment
				if (d2 < Personal * Personal) {           // separation
					sx -= dx / (d2 + 0.05f); sy -= dy / (d2 + 0.05f);
				}
			};
			if (brute)
				for (size_t j = 0; j < boids.size(); j++) look(int(j));
			else
				hash.near(b.x, b.y, look);

			Boid &m = moved[i];
			m.vx *= 0.85f;   // a sheep left alone slows down
			m.vy *= 0.85f;
			if (seen) {
				m.vx += 0.01f * cx / seen + 0.05f * (ax / seen - b.vx) + 0.04f * sx;
				m.vy += 0.01f * cy / seen + 0.05f * (ay / seen - b.vy) + 0.04f * sy;
			}
			float fx = b.x - dogX, fy = b.y - dogY;
			float far = std::sqrt(fx * fx + fy * fy);
			if (far < Fear && far > 0.01f) {
				float push = 0.18f * (1 - far / Fear);
				m.vx += push * fx / far;
				m.vy += push * fy / far;
			}
			float speed = std::sqrt(m.vx * m.vx + m.vy * m.vy);
			if (speed > TopSpeed) {
				m.vx *= TopSpeed / speed;
				m.vy *= TopSpeed / speed;
			}
			m.x += m.vx;
			m.y += m.vy;
			if (m.x < 0)            { m.x = 0;               m.vx = -m.vx; }
			if (m.y < 0)            { m.y = 0;               m.vy = -m.vy; }
			if (m.x > width - 1)    { m.x = width - 1;       m.vx = -m.vx; }
			if (m.y > height - 1)   { m.y = height - 1;      m.vy = -m.vy; }
		}
		boids.swap(moved);
	}
	// ANCHOR_END: flock
};

}
