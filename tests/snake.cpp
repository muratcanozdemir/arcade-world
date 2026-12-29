// The robots under the Snake game. Run from snake/, where world.rw is.
#include <cstdio>
#include "robots.h"

int main()
{
	int failures = 0;
	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++)
			if (!Reachable(x, y)) { std::printf("cell %d,%d is walled in\n", x, y); failures++; }

	Robot head(2, 0), tail(1, 0), tip(0, 0);
	const Direction path[] = { east, north, north, east, east, south };
	for (Direction d : path) {
		int hx = head.getX(), hy = head.getY(), tx = tail.getX(), ty = tail.getY();
		head.Turn(d);
		head.Move();
		Follow(tail, head.backX(), head.backY());
		Follow(tip, tail.backX(), tail.backY());
		if (!head.IsAlive() || tail.getX() != hx || tail.getY() != hy || tip.getX() != tx || tip.getY() != ty) {
			std::printf("the tail did not follow\n");
			failures++;
		}
	}
	std::printf(failures ? "%d failures\n" : "snake tests passed\n", failures);
	return failures != 0;
}
