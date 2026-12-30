// Draught: a fire in a house full of sleepers. Open and shut the doors and
// windows so that the wind takes the smoke out without taking it past them.
#pragma once
#include "fluid.hpp"
#include "game.hpp"
#include "houses.hpp"

namespace arcade {

class Draught : public Game {
public:
	static constexpr int MinSide = 16, MaxSide = 24;
	static constexpr int Night = 600;       // steps until the fire is out
	static constexpr double Enough = 30;    // of smoke breathed, to be overcome
	static constexpr int Grace = 80;        // steps that a plan allows for walking

	struct Opening {
		int cell;
		Dir side;
		bool window, open;
		int room, other;   // the rooms on the two sides; other is -1 for outdoors
	};
	struct Sleeper {
		int cell;
		double breathed;
	};
	std::vector<Opening> openings;
	std::vector<Sleeper> sleepers;
	std::vector<uint8_t> plan;   // one way to win: which openings to leave open
	Air air;
	Dir wind;                    // the side that it blows on
	int player = 0, hours = 0;

	Draught(int size, uint32_t seed)
	    : Game(side(size), side(size), seed), air(grid.width(), grid.height()), wind(West)
	{
		draw_up(Houses[grid.width() > MinSide][seed % HouseCount]);
		focus = player;
		describe();
	}

	static int side(int size) { return size < MaxSide ? MinSide : MaxSide; }

	// The house that a number stands for.
	void draw_up(uint32_t house)
	{
		rng = Rng(house * 2654435761u);
		build();
		plan.clear();
		reset(initial());
	}

	// ANCHOR: worthy
	// A house is worth playing if thoughtless moves lose it and yet it can be
	// won. Finding that out takes seconds, so it is done beforehand, and the
	// game keeps a list of the numbers of such houses.
	bool worthy(uint32_t house)
	{
		draw_up(house);
		if (lazy() || !findPlan()) return false;
		trim();
		return true;
	}
	// ANCHOR_END: worthy

	std::vector<uint8_t> initial() const { return start; }

	void mode() override
	{
		air.limit = air.limit > 1 ? 1 : 200;
		describe();
	}

	// The opening on a side of a cell, from either side of it.
	int openingAt(int c, Dir side) const
	{
		for (int i = 0; i < int(openings.size()); i++) {
			const Opening &o = openings[i];
			if (o.cell == c && o.side == side) return i;
			if (!o.window && beyond(o.cell, o.side) == c && opposite(o.side) == side) return i;
		}
		return -1;
	}

	void set(int i, bool open)
	{
		Opening &o = openings[i];
		o.open = open;
		if (o.window) {
			for (Air::Window &a : air.windows)
				if (a.cell == o.cell && a.side == o.side) a.k = open ? 1 : Air::Gap;
		} else {
			grid.setWall(o.cell, o.side, !open);
			air.k[o.side == North ? 1 : 0][o.cell] = open ? 1 : Air::Gap;
		}
	}

	// Doors, shut or open, do not stop you; only walls do.
	void tick(Dir key) override
	{
		if (result != Playing) return;
		if (key != NoDir) {
			facing = key;
			int i = openingAt(player, key);
			if (grid.step(player, key) >= 0) player = grid.step(player, key);
			else if (i >= 0 && !openings[i].window) player = beyond(player, key);
		}
		focus = player;
		breathe();
		describe();
	}

	// Space works the door or window that you last walked at, or else any beside you.
	void act() override
	{
		if (result != Playing) return;
		int i = openingAt(player, facing);
		for (int d = 0; d < 4 && i < 0; d++) i = openingAt(player, Dir(d));
		// Having gone through a door, you are facing away from it.
		if (openingAt(player, facing) < 0 && openingAt(player, opposite(facing)) >= 0) i = openingAt(player, opposite(facing));
		if (i >= 0) set(i, !openings[i].open);
		describe();
	}

	// Whether everyone lives if the openings are put so after that many steps.
	bool survives(int after, const std::vector<uint8_t> &open)
	{
		reset(initial());
		while (result == Playing) {
			if (hours == after)
				for (int i = 0; i < int(openings.size()); i++) set(i, open[i]);
			breathe();
		}
		bool won = result == Won;
		reset(initial());
		return won;
	}

protected:
	void draw(Frame &f) override
	{
		for (int c = 0; c < grid.size(); c++) {
			if (air.smoke[c] > 0.02) f.mark(Tint, cx(c), cy(c), -float(0.75 * air.smoke[c]));
		}
		for (const Opening &o : openings) {
			float x = cx(o.cell) + 0.5f * ((o.side == East) - (o.side == West));
			float y = cy(o.cell) + 0.5f * ((o.side == North) - (o.side == South));
			bool upright = o.side == East || o.side == West;
			// A shut one lies across the gap, an open one stands out from it.
			float along = o.open ? 0.12f : 0.5f, across = o.open ? 0.4f : 0.14f;
			float w = upright ? across : along, h = upright ? along : across;
			if (o.open) (upright ? y : x) -= 0.45f;
			int colour = o.window ? Water : Barricade;
			f.mark(Fan, x - w, y - h, float(colour));
			f.mark(Vertex, x + w, y - h);
			f.mark(Vertex, x + w, y + h);
			f.mark(Vertex, x - w, y + h);
		}
		if (overlay)
			for (int c = 0; c < grid.size(); c++) {
				double vx, vy;
				air.velocity(c, vx, vy);
				// Slow air is lengthened, so that its way can be seen.
				double speed = std::sqrt(vx * vx + vy * vy);
				if (speed < 0.002) continue;
				double reach = std::min(0.9, 2.5 * std::sqrt(speed)) / speed;
				f.mark(Line, cx(c), cy(c), float(cx(c) + reach * vx), float(cy(c) + reach * vy));
				f.mark(Ring, cx(c), cy(c), 0.05f);   // where it starts
			}
		f.sprite(cx(air.fire), cy(air.fire), Red, NoDir);
		for (const Sleeper &s : sleepers) {
			f.sprite(cx(s.cell), cy(s.cell), s.breathed >= Enough ? Grey : White, NoDir);
			f.mark(Text, cx(s.cell), cy(s.cell), float(std::min(100, int(100 * s.breathed / Enough))));
		}
		f.sprite(cx(player), cy(player), Yellow, NoDir);
	}

private:
	std::vector<uint8_t> start;
	std::vector<int> room;   // of each cell
	int rooms = 0;
	Dir facing = North;

	int beyond(int c, Dir d) const
	{
		const int offset[] = { 1, -1, grid.width(), -grid.width() };
		return c + offset[d];
	}

	void reset(const std::vector<uint8_t> &open)
	{
		for (std::vector<double> *v : { &air.q[0], &air.q[1], &air.p, &air.smoke }) std::fill(v->begin(), v->end(), 0.0);
		for (Air::Window &a : air.windows) a.q = 0;
		for (int i = 0; i < int(openings.size()); i++) set(i, open[i]);
		for (Sleeper &s : sleepers) s.breathed = 0;
		air.escaped = 0;
		hours = 0;
		result = Playing;
	}

	void breathe()
	{
		air.step();
		hours++;
		for (Sleeper &s : sleepers) {
			if (air.smoke[s.cell] > 0.1) s.breathed += air.smoke[s.cell];
			if (s.breathed >= Enough) result = Lost;
		}
		if (result == Playing && hours >= Night) result = Won;
	}

	// Cut a rectangle in two, and the parts again, until the rooms are small.
	void divide(int x, int y, int w, int h)
	{
		if (w <= 7 && h <= 7) {
			for (int j = y; j < y + h; j++)
				for (int i = x; i < x + w; i++) room[grid.cell(i, j)] = rooms;
			rooms++;
			return;
		}
		if (w >= h) {
			int at = 3 + rng.below(w - 5);
			divide(x, y, at, h);
			divide(x + at, y, w - at, h);
		} else {
			int at = 3 + rng.below(h - 5);
			divide(x, y, w, at);
			divide(x, y + at, w, h - at);
		}
	}

	void build()
	{
		grid = Grid(grid.width(), grid.height());
		room.assign(grid.size(), 0);
		rooms = 0;
		divide(0, 0, grid.width(), grid.height());
		wind = Dir(rng.below(4));

		openings.clear();
		air = Air(grid.width(), grid.height());
		// Every pair of rooms that share a wall get a door in it, and every
		// room a window in each outer wall.
		std::vector<std::vector<std::pair<int, Dir> > > shared(size_t(rooms) * (rooms + 4));
		for (int c = 0; c < grid.size(); c++) {
			for (Dir d : { East, North }) {
				bool edge = d == East ? grid.x(c) == grid.width() - 1 : grid.y(c) == grid.height() - 1;
				if (edge) continue;
				int a = room[c], b = room[beyond(c, d)];
				if (a == b) {
					air.k[d == North][c] = 1;
				} else {
					grid.setWall(c, d, true);
					shared[size_t(std::min(a, b)) * (rooms + 4) + std::max(a, b)].push_back({ c, d });
				}
			}
			for (int d = 0; d < 4; d++) {
				bool outer = d == East ? grid.x(c) == grid.width() - 1 : d == West ? grid.x(c) == 0 :
				             d == North ? grid.y(c) == grid.height() - 1 : grid.y(c) == 0;
				if (outer) shared[size_t(room[c]) * (rooms + 4) + rooms + d].push_back({ c, Dir(d) });
			}
		}
		for (int a = 0; a < rooms; a++)
			for (int b = 0; b < rooms + 4; b++) {
				const auto &faces = shared[size_t(a) * (rooms + 4) + b];
				if (faces.empty()) continue;
				// Away from the corners, where there is room to choose.
				std::pair<int, Dir> at = faces[faces.size() > 2 ? 1 + rng.below(int(faces.size()) - 2) : 0];
				if (b < rooms) {
					openings.push_back({ at.first, at.second, false, false, a, b });
				} else {
					Dir side = at.second;
					double outside = side == wind ? 1.5 : side == opposite(wind) ? 0 : 0.75;
					air.windows.push_back({ at.first, side, outside, Air::Gap, 0, 0 });
					openings.push_back({ at.first, side, true, false, a, -1 });
				}
			}

		air.fire = rng.below(grid.size());
		sleepers.clear();
		int want = 3 + grid.width() / 12;
		std::vector<uint8_t> taken(rooms, 0);
		taken[room[air.fire]] = 1;
		for (int tries = 0; int(sleepers.size()) < want && tries < 200; tries++) {
			int c = rng.below(grid.size());
			if (taken[room[c]]) continue;
			taken[room[c]] = 1;
			sleepers.push_back({ c, 0 });
		}
		// Most doors stand open when the fire starts, and the windows are shut.
		start.assign(openings.size(), 0);
		for (int i = 0; i < int(openings.size()); i++) {
			start[i] = !openings[i].window && rng.below(4) > 0;
			set(i, start[i]);
		}
		player = rng.below(grid.size());
	}

	// ANCHOR: lazy
	// Whether the sleepers live without any thought: with nothing done, with
	// every window or everything opened or shut, with any one door or window worked, or with
	// all of them set by chance.
	bool lazy()
	{
		std::vector<uint8_t> all(openings.size(), 1), windows = start;
		for (int i = 0; i < int(openings.size()); i++)
			if (openings[i].window) windows[i] = 1;
		std::vector<uint8_t> none(openings.size(), 0);
		if (survives(0, start) || survives(0, windows) || survives(0, all) || survives(0, none)) return true;
		for (int i = 0; i < int(openings.size()); i++) {
			std::vector<uint8_t> one = start;
			one[i] ^= 1;
			if (survives(0, one)) return true;
		}
		// Nor may setting everything by chance be any good.
		Rng chance(1);
		for (int t = 0; t < 20; t++) {
			std::vector<uint8_t> any(openings.size());
			for (uint8_t &o : any) o = uint8_t(chance.next() >> 7 & 1);
			if (survives(0, any)) return true;
		}
		return false;
	}
	// ANCHOR_END: lazy

	// Leave as they were all the doors and windows that need not be touched.
	void trim()
	{
		for (int i = 0; i < int(openings.size()); i++) {
			if (plan[i] == start[i]) continue;
			plan[i] = start[i];
			if (!survives(Grace, plan)) plan[i] ^= 1;
		}
	}

	// ANCHOR: plan
	// A way for the smoke: from the fire's room, through rooms where nobody
	// sleeps, to a window out of the wind. Shut everything else. Try it as it is,
	// and with a window to the wind open behind the fire to push.
	bool findPlan()
	{
		std::vector<uint8_t> asleep(rooms, 0);
		for (const Sleeper &s : sleepers) asleep[room[s.cell]] = 1;
		std::vector<int> through(rooms, -1), queue(1, room[air.fire]);
		std::vector<uint8_t> seen(rooms, 0);
		seen[room[air.fire]] = 1;
		for (size_t head = 0; head < queue.size(); head++) {
			int at = queue[head];
			for (int i = 0; i < int(openings.size()); i++) {
				const Opening &o = openings[i];
				if (o.window) {
					if (o.room != at || o.side != opposite(wind)) continue;
					plan.assign(openings.size(), 0);
					plan[i] = 1;
					for (int r = at; r != room[air.fire];) {
						const Opening &door = openings[through[r]];
						plan[through[r]] = 1;
						r = door.room == r ? door.other : door.room;
					}
					if (survives(Grace, plan)) return true;
					for (int k = 0; k < int(openings.size()); k++)
						if (openings[k].window && openings[k].room == room[air.fire] && openings[k].side == wind) plan[k] = 1;
					if (survives(Grace, plan)) return true;
				} else if (o.room == at || o.other == at) {
					int to = o.room == at ? o.other : o.room;
					if (seen[to] || asleep[to]) continue;
					seen[to] = 1;
					through[to] = i;
					queue.push_back(to);
				}
			}
		}
		return false;
	}
	// ANCHOR_END: plan

	void describe()
	{
		const char *from[] = { "east", "west", "north", "south" };
		if (result == Won) status = "The fire is out and everyone woke up.";
		else if (result == Lost) status = "The smoke reached someone for too long.";
		else {
			status = std::string("Wind from the ") + from[wind] + ". Fire burns for " +
			         std::to_string((Night - hours + 9) / 10) + " s more.";
			if (overlay || air.limit == 1)
				status += " Pressure solve iterations: " + std::to_string(air.used) + ", worst cell out by " +
				          std::to_string(int(air.error() * 1000 + 0.5)) + " thousandths.";
		}
	}
};

}
