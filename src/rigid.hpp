// Rigid boxes in a vertical plane: separating axes to find where they touch,
// and sequential impulses to push them apart. y grows upwards.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace arcade {

struct Vec {
	double x, y;
	Vec operator+(Vec o) const { return { x + o.x, y + o.y }; }
	Vec operator-(Vec o) const { return { x - o.x, y - o.y }; }
	Vec operator*(double k) const { return { x * k, y * k }; }
	double dot(Vec o) const { return x * o.x + y * o.y; }
	double cross(Vec o) const { return x * o.y - y * o.x; }
};
// The velocity that turning at rate w gives to a point at r from the centre.
inline Vec turn(double w, Vec r) { return { -w * r.y, w * r.x }; }

struct Box {
	Vec p;            // centre
	double hw, hh;    // half width and height
	double angle = 0;
	Vec v{ 0, 0 };
	double w = 0;     // rate of turning
	double mass = 0, inertia = 0;   // both inverted; nothing moves a box with zero

	Box(double x, double y, double halfWidth, double halfHeight, double density)
	    : p{ x, y }, hw(halfWidth), hh(halfHeight)
	{
		if (density > 0) {
			double m = 4 * hw * hh * density;
			mass = 1 / m;
			inertia = 3 / (m * (hw * hw + hh * hh));
		}
	}
	// Anticlockwise from the lower left.
	void corners(Vec out[4]) const
	{
		Vec a{ std::cos(angle) * hw, std::sin(angle) * hw }, b{ -std::sin(angle) * hh, std::cos(angle) * hh };
		out[0] = p - a - b;
		out[1] = p + a - b;
		out[2] = p + a + b;
		out[3] = p - a + b;
	}
};

struct Contact {
	Vec at;
	double depth;
	int id;   // which faces and which end, to know it again in the next step
	double pn = 0, pt = 0;   // the impulses applied there so far
};

// ANCHOR: sat
// Two convex shapes are apart if, along the outward normal of some face of one,
// all of the other lies beyond that face. If no face separates them, the face
// that comes closest to doing so is the one they touch on.
inline double separation(const Vec a[4], const Vec b[4], int &face)
{
	double best = -1e30;
	for (int i = 0; i < 4; i++) {
		Vec e = a[(i + 1) % 4] - a[i];
		double length = std::sqrt(e.dot(e));
		Vec n{ e.y / length, -e.x / length };
		double least = 1e30;
		for (int k = 0; k < 4; k++) least = std::min(least, n.dot(b[k] - a[i]));
		if (least > best) {
			best = least;
			face = i;
		}
	}
	return best;
}
// ANCHOR_END: sat

// Where two boxes overlap: at most two points, and the normal from a to b.
inline std::vector<Contact> collide(const Box &a, const Box &b, Vec &normal)
{
	Vec ca[4], cb[4];
	a.corners(ca);
	b.corners(cb);
	int fa = 0, fb = 0;
	double sa = separation(ca, cb, fa);
	if (sa > 0) return {};
	double sb = separation(cb, ca, fb);
	if (sb > 0) return {};
	// ANCHOR: clip
	// The face that nearly separates them is the reference. Keep the part of the
	// other box's facing edge that lies beside it and behind it. A slight
	// preference for a stops the choice flickering between equals.
	bool flip = sb > sa + 0.001;
	const Vec *ref = flip ? cb : ca, *inc = flip ? ca : cb;
	int face = flip ? fb : fa;
	Vec r0 = ref[face], r1 = ref[(face + 1) % 4];
	Vec along = r1 - r0;
	along = along * (1 / std::sqrt(along.dot(along)));
	Vec out{ along.y, -along.x };
	int other = 0;
	double most = 1e30;
	for (int i = 0; i < 4; i++) {   // the edge that faces the reference most squarely
		Vec e = inc[(i + 1) % 4] - inc[i];
		double facing = Vec{ e.y, -e.x }.dot(out) / std::sqrt(e.dot(e));
		if (facing < most) {
			most = facing;
			other = i;
		}
	}
	Vec seg[2] = { inc[other], inc[(other + 1) % 4] };
	for (int side = 0; side < 2; side++) {
		Vec n = side ? along : along * -1;
		double limit = n.dot(side ? r1 : r0);
		double d0 = n.dot(seg[0]) - limit, d1 = n.dot(seg[1]) - limit;
		if (d0 > 0 && d1 > 0) return {};
		if (d0 > 0) seg[0] = seg[0] + (seg[1] - seg[0]) * (d0 / (d0 - d1));
		if (d1 > 0) seg[1] = seg[1] + (seg[0] - seg[1]) * (d1 / (d1 - d0));
	}
	std::vector<Contact> contacts;
	for (int i = 0; i < 2; i++) {
		double d = out.dot(seg[i] - r0);
		if (d <= 0) contacts.push_back({ seg[i], -d, (flip << 6) | (face << 4) | (other << 2) | i });
	}
	// ANCHOR_END: clip
	normal = flip ? out * -1 : out;
	return contacts;
}

class World {
public:
	static constexpr double Gravity = 10, Friction = 0.6, Slop = 0.01;
	std::vector<Box> boxes;
	int iterations = 20;
	bool warm = true;   // start each step from the impulses of the last one

	struct Touch {
		int a, b;
		Vec normal;
		std::vector<Contact> points;
	};
	std::vector<Touch> touches;

	void step(double dt)
	{
		for (Box &b : boxes)
			if (b.mass > 0) b.v.y -= Gravity * dt;
		std::map<std::pair<int, int>, std::vector<Contact> > before;
		for (const Touch &t : touches) before[{ t.a, t.b }] = t.points;
		touches.clear();
		for (int i = 0; i < int(boxes.size()); i++)
			for (int j = i + 1; j < int(boxes.size()); j++) {
				const Box &a = boxes[i], &b = boxes[j];
				if (a.mass == 0 && b.mass == 0) continue;
				double reach = a.hw + a.hh + b.hw + b.hh;
				if (std::fabs(a.p.x - b.p.x) > reach || std::fabs(a.p.y - b.p.y) > reach) continue;
				Touch t{ i, j, { 0, 0 }, {} };
				t.points = collide(a, b, t.normal);
				if (!t.points.empty()) touches.push_back(t);
			}
		// ANCHOR: warm
		// A stack needs much the same impulses from one step to the next, so put
		// last step's on at once and solve only for the difference.
		if (warm)
			for (Touch &t : touches) {
				auto old = before.find({ t.a, t.b });
				if (old == before.end()) continue;
				for (Contact &c : t.points)
					for (const Contact &o : old->second)
						if (o.id == c.id) {
							c.pn = o.pn;
							c.pt = o.pt;
							push(t, c, t.normal * c.pn + tangent(t) * c.pt);
						}
			}
		// ANCHOR_END: warm
		for (int i = 0; i < iterations; i++)
			for (Touch &t : touches)
				for (Contact &c : t.points) solve(t, c, dt);
		for (Box &b : boxes) {
			if (b.mass == 0) continue;
			b.p = b.p + b.v * dt;
			b.angle += b.w * dt;
		}
	}

	// The fastest that any box moves or turns.
	double speed() const
	{
		double most = 0;
		for (const Box &b : boxes) most = std::max({ most, std::sqrt(b.v.dot(b.v)), std::fabs(b.w) });
		return most;
	}

private:
	static Vec tangent(const Touch &t) { return { t.normal.y, -t.normal.x }; }

	void push(const Touch &t, const Contact &c, Vec impulse)
	{
		Box &a = boxes[t.a], &b = boxes[t.b];
		a.v = a.v - impulse * a.mass;
		a.w -= a.inertia * (c.at - a.p).cross(impulse);
		b.v = b.v + impulse * b.mass;
		b.w += b.inertia * (c.at - b.p).cross(impulse);
	}

	// How fast b moves away from a at the contact.
	Vec closing(const Touch &t, const Contact &c) const
	{
		const Box &a = boxes[t.a], &b = boxes[t.b];
		return b.v + turn(b.w, c.at - b.p) - a.v - turn(a.w, c.at - a.p);
	}

	// How hard it is to change the velocity at the contact along n.
	double effective(const Touch &t, const Contact &c, Vec n) const
	{
		const Box &a = boxes[t.a], &b = boxes[t.b];
		double ra = (c.at - a.p).cross(n), rb = (c.at - b.p).cross(n);
		return 1 / (a.mass + b.mass + a.inertia * ra * ra + b.inertia * rb * rb);
	}

	// ANCHOR: impulse
	// Stop the two approaching at this point, then stop them sliding. What is
	// clamped is the total so far: a contact may give back part of what it has
	// pushed, but may never pull. Friction is at most a share of the push.
	void solve(Touch &t, Contact &c, double dt)
	{
		Vec n = t.normal;
		// A small extra speed, to work off whatever has already sunk in.
		double bias = 0.2 / dt * std::max(0.0, c.depth - Slop);
		double p = effective(t, c, n) * (bias - closing(t, c).dot(n));
		double total = std::max(0.0, c.pn + p);
		push(t, c, n * (total - c.pn));
		c.pn = total;

		Vec s = tangent(t);
		double q = -effective(t, c, s) * closing(t, c).dot(s);
		double most = Friction * c.pn;
		double slid = std::max(-most, std::min(c.pt + q, most));
		push(t, c, s * (slid - c.pt));
		c.pt = slid;
	}
	// ANCHOR_END: impulse
};

}
