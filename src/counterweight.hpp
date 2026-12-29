// Counterweight: build a tower at each end of a seesaw, up to the two flags,
// and leave the beam level.
#pragma once
#include "game.hpp"
#include "rigid.hpp"

namespace arcade {

class Counterweight : public Game {
public:
	static constexpr int Side = 16;
	static constexpr int Centre = 8, Arm = 4;   // the flags stand Arm cells out
	static constexpr double Top = 7;            // the height to reach
	static constexpr int Beam = 2;              // ground, fulcrum, then the beam
	static constexpr double Level = 0.05, Quiet = 0.1;

	struct Crate {
		int w, h;
	};
	World world;
	std::vector<Crate> queue;   // the next one is last
	int crane = Centre;

	Counterweight(int, uint32_t seed) : Game(Side, Side, seed)
	{
		world.boxes.push_back(Box(Centre, 0, 20, 0.5, 0));       // ground
		world.boxes.push_back(Box(Centre, 1, 2, 0.5, 0));        // fulcrum
		world.boxes.push_back(Box(Centre, 1.75, 6, 0.25, 1));    // beam
		// Two of everything, one after the other, so that what goes on one side
		// can be matched on the other. The next crate is at the back: the big
		// pair comes first, to stand on, and the rest in any order.
		std::vector<Crate> kinds = { { 2, 1 }, { 2, 1 }, { 1, 1 }, { 1, 1 } };
		for (int i = int(kinds.size()) - 1; i > 0; i--) std::swap(kinds[i], kinds[rng.below(i + 1)]);
		kinds.push_back({ 2, 2 });
		for (Crate c : kinds) {
			queue.push_back(c);
			queue.push_back(c);
		}
		focus = grid.cell(Centre, Side / 2);
		describe();
	}

	void mode() override { world.warm = !world.warm; describe(); }
	void rotate() override
	{
		if (!queue.empty()) std::swap(queue.back().w, queue.back().h);
	}

	double tilt() const { return world.boxes[Beam].angle; }
	bool still() const { return world.speed() < Quiet; }

	// The height of the highest corner standing within a cell of x.
	double height(double x, double reach = 1) const
	{
		double most = 0.5;
		for (size_t i = 1; i < world.boxes.size(); i++) {
			Vec c[4];
			world.boxes[i].corners(c);
			double lo = 1e30, hi = -1e30, top = -1e30;
			for (const Vec &v : c) {
				lo = std::min(lo, v.x);
				hi = std::max(hi, v.x);
				top = std::max(top, v.y);
			}
			if (hi > x - reach + 0.01 && lo < x + reach - 0.01) most = std::max(most, top);
		}
		return most;
	}
	bool reached(int side) const { return height(Centre + side * Arm) >= Top - 0.1; }

	// The crane lowers a crate to just above whatever lies under it.
	void act() override
	{
		if (result != Playing || queue.empty() || !still()) return;
		Crate c = queue.back();
		queue.pop_back();
		double y = height(crane, c.w / 2.0) + c.h / 2.0 + 0.05;
		world.boxes.push_back(Box(crane, y, c.w / 2.0, c.h / 2.0, 1));
		settled = 0;
		describe();
	}

	void tick(Dir key) override
	{
		if (result != Playing) return;
		if (key == East) crane = std::min(Side - 2, crane + 1);
		if (key == West) crane = std::max(1, crane - 1);
		for (int i = 0; i < 2; i++) world.step(1.0 / 60);
		settled = still() ? settled + 1 : 0;
		// ANCHOR: won
		if (settled >= 30 && reached(-1) && reached(1) && std::fabs(tilt()) < Level)
			result = Won;
		else if (queue.empty() && (settled >= 90 || ++spare > 900))   // or it never rests
			result = Lost;
		// ANCHOR_END: won
		describe();
	}

protected:
	void draw(Frame &f) override
	{
		for (int x = 0; x < Side; x++) f.floor[grid.cell(x, 0)] = Barricade;
		for (size_t i = 1; i < world.boxes.size(); i++) {
			Vec c[4];
			world.boxes[i].corners(c);
			int colour = i == 1 ? Barricade : i == size_t(Beam) ? Pen : Crate0 + int(i) % 6;
			f.mark(Fan, float(c[0].x), float(c[0].y), float(colour));
			for (int k = 1; k < 4; k++) f.mark(Vertex, float(c[k].x), float(c[k].y));
		}
		for (int side : { -1, 1 }) {
			float x = float(Centre + side * Arm);
			f.mark(Line, x - 1, float(Top), x + 1, float(Top));
			f.sprite(x, float(Top), reached(side) ? Green : Red, NoDir);
		}
		if (result == Playing && !queue.empty()) {
			float hw = queue.back().w / 2.0f, hh = queue.back().h / 2.0f, x = float(crane), y = Side - 2.0f;
			f.mark(Line, x - hw, y - hh, x + hw, y - hh);
			f.mark(Line, x + hw, y - hh, x + hw, y + hh);
			f.mark(Line, x + hw, y + hh, x - hw, y + hh);
			f.mark(Line, x - hw, y + hh, x - hw, y - hh);
			f.mark(Line, x, y + hh, x, Side - 0.5f);
		}
		if (overlay)   // where the boxes touch, and how hard each point pushes
			for (const World::Touch &t : world.touches)
				for (const Contact &c : t.points) {
					Vec to = c.at + t.normal * (c.pn * 4);
					f.mark(Ring, float(c.at.x), float(c.at.y), 0.1f);
					f.mark(Line, float(c.at.x), float(c.at.y), float(to.x), float(to.y));
				}
	}

private:
	int settled = 0, spare = 0;

	void describe()
	{
		if (result == Won) status = "Both flags, and level.";
		else if (result == Lost) status = "No crates left.";
		else {
			int degrees = int(std::fabs(tilt()) * 57.3 + 0.5);
			status = std::to_string(queue.size()) + " crates left. Beam " +
			         (degrees ? std::to_string(degrees) + " degrees down to the " + (tilt() > 0 ? "west" : "east") : "level") +
			         ". Warm start " + (world.warm ? "on." : "off.");
		}
	}
};

}
