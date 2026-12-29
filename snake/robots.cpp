// The robots, drawn on a canvas.
#include <emscripten.h>
#include <fstream>
#include <map>
#include <set>
#include <tuple>
#include <utility>
#include "robots.h"
#include "platform.h"

// ---- page glue ----
EM_JS(void, jsClear, (), { ui.clear(); });
EM_JS(void, jsWall, (int x, int y, int horizontal), { ui.wall(x, y, horizontal); });
EM_JS(void, jsCount, (int x, int y, int n), { ui.count(x, y, n); });
EM_JS(void, jsRobot, (int x, int y, int dir, int color, int stalled, int bag),
      { ui.robot(x, y, dir, color, stalled, bag); });
EM_JS(void, jsAsk, (const char *text), { ui.open(UTF8ToString(text), true); });
EM_JS(void, jsTell, (const char *text), { ui.open(UTF8ToString(text), false); });
EM_JS(int, jsDialogOpen, (), { return ui.isOpen ? 1 : 0; });
EM_JS(void, jsAnswer, (char *out, int size), { stringToUTF8(ui.answer, out, size); });
EM_JS(int, jsTakeKey, (int key), {
	if (ui.key !== key) return 0;
	ui.key = -1;
	return 1;
});

void Sleep(int milliseconds) { emscripten_sleep(milliseconds > 0 ? milliseconds : 0); }
bool IsPressed(int key) { return jsTakeKey(key) != 0; }

// ---- world ----
// A wall is stored as the west or south side of a cell.
typedef std::tuple<int, int, bool> Wall;   // x, y, horizontal (south side)

static Wall wallAt(int x, int y, Direction dir)
{
	if (dir == east)  return Wall(x + 1, y, false);
	if (dir == west)  return Wall(x, y, false);
	if (dir == north) return Wall(x, y + 1, true);
	return Wall(x, y, true);
}

struct World
{
	std::set<Wall> walls;
	std::map<std::pair<int, int>, int> cells;

	World()
	{
		std::ifstream f("world.rw");
		char cm;
		int x, y, n;
		while (f >> cm >> x >> y)
		{
			if (cm == 'c' && f >> n) cells[std::make_pair(x, y)] = n;
			else if (cm == 'e') walls.insert(wallAt(x, y, east));
			else if (cm == 'w') walls.insert(wallAt(x, y, west));
			else if (cm == 'n') walls.insert(wallAt(x, y, north));
			else if (cm == 's') walls.insert(wallAt(x, y, south));
		}
	}
};

static World &world()
{
	static World w;
	return w;
}

// ---- drawing ----
struct RobotWindow
{
	static void Redraw()
	{
		jsClear();
		for (const Wall &w : world().walls)
			jsWall(std::get<0>(w), std::get<1>(w), std::get<2>(w));
		for (const auto &c : world().cells)
			if (c.second) jsCount(c.first.first, c.first.second, c.second);
		Robot *p = Robot::list;
		if (p) do
		{
			if (p->visible)
				jsRobot(p->xPos, p->yPos, p->direction, p->color, p->stalled, p->bag);
			p = p->next;
		} while (p != Robot::list);
	}
};

static void ShortDelay(Robot *p)
{
	static Robot *last = 0;
	Sleep(last == p ? 80 / 3 : 80);
	last = p;
}

static void MoveDelay(Robot *p)
{
	static Robot *last = 0;
	Sleep(last == p ? 50 : 25);
	last = p;
}

static void Target(int x, int y, Direction dir, int &nx, int &ny)
{
	static const int dx[] = { 1, -1, 0, 0 };
	static const int dy[] = { 0, 0, 1, -1 };
	nx = x + dx[dir];
	ny = y + dy[dir];
}

// ---- Robot ----
Robot *Robot::list = 0;

Robot::Robot(int x, int y, Direction dir, int things)
	: xPos(x), yPos(y), direction(dir), color(yellow), bag(things > 0 ? things : 0),
	  stalled(false), visible(true)
{
	if (list == 0)
		list = next = prev = this;
	else
	{
		prev = list->prev;
		next = list;
		next->prev = prev->next = this;
	}
	RobotWindow::Redraw();
}

Robot::~Robot()
{
	prev->next = next;
	next->prev = prev;
	if (list == this)
		list = next == this ? 0 : next;
}

bool Robot::FacingWall()
{
	if (direction == west && xPos == 0) return true;
	if (direction == south && yPos == 0) return true;
	return world().walls.count(wallAt(xPos, yPos, direction)) != 0;
}

bool Robot::Blocked()
{
	if (FacingWall()) return true;
	int x, y;
	Target(xPos, yPos, direction, x, y);
	for (Robot *p = next; p != this; p = p->next)
		if (p->xPos == x && p->yPos == y) return true;
	return false;
}

void Robot::Move(int distance)
{
	for (int i = 0; i < distance && !stalled; i++)
	{
		MoveDelay(this);
		if (!Blocked())
			Target(xPos, yPos, direction, xPos, yPos);
		else
		{
			stalled = true;
			if (!FacingWall())
			{
				int x, y;
				Target(xPos, yPos, direction, x, y);
				for (Robot *p = next; p != this; p = p->next)
					if (p->xPos == x && p->yPos == y) p->stalled = true;
			}
		}
		RobotWindow::Redraw();
	}
}

void Robot::Teleport(int x, int y, Direction d)
{
	ShortDelay(this);
	bool occupied = false;
	for (Robot *p = next; p != this; p = p->next)
		if (p->xPos == x && p->yPos == y)
			p->stalled = occupied = true;

	if (occupied)
		stalled = true;
	else
	{
		xPos = x;
		yPos = y;
		direction = d;
		visible = true;
	}
	RobotWindow::Redraw();
}

void Robot::Resurrect(int x, int y)
{
	Teleport(x, y, direction);
	bag = 0;
	stalled = false;
	RobotWindow::Redraw();
}

bool Robot::CellEmpty() { return GetCellCount(xPos, yPos) == 0; }

bool Robot::PickThing()
{
	if (stalled || CellEmpty()) return false;
	world().cells[std::make_pair(xPos, yPos)]--;
	bag++;
	RobotWindow::Redraw();
	return true;
}

bool Robot::PutThing()
{
	if (stalled || bag <= 0) return false;
	world().cells[std::make_pair(xPos, yPos)]++;
	bag--;
	RobotWindow::Redraw();
	return true;
}

// The stalled check keeps a dead robot from looping here forever.
void Robot::PickAll() { while (PickThing()) {} }
void Robot::PutAll(int n) { for (int i = 0; i < n; i++) PutThing(); }

void Robot::SetColor(Color c)
{
	if (stalled) return;
	color = c;
	RobotWindow::Redraw();
	ShortDelay(this);
}

void Robot::Turn(Direction d) { direction = d; }
Direction Robot::GetDirection() { return direction; }
int Robot::getX() const { return xPos; }
int Robot::getY() const { return yPos; }
int Robot::backX() { return direction == west ? xPos + 1 : direction == east ? xPos - 1 : xPos; }
int Robot::backY() { return direction == south ? yPos + 1 : direction == north ? yPos - 1 : yPos; }
int Robot::ThingsInBag() { return bag; }
void Robot::SetName(string n) { name = n; }
string Robot::GetName() { return name; }
void Robot::SetVisible(bool v) { visible = v; RobotWindow::Redraw(); }
bool Robot::IsVisible() { return visible; }
bool Robot::IsAlive() { return !stalled; }

// ---- free functions ----
static void WaitForDialog()
{
	while (jsDialogOpen()) emscripten_sleep(30);
}

void ShowMessage(string message)
{
	jsTell(message.c_str());
	WaitForDialog();
}

void GetInput(string prompt, string &var)
{
	RobotWindow::Redraw();
	jsAsk(prompt.c_str());
	WaitForDialog();
	char answer[128];
	jsAnswer(answer, sizeof answer);
	var = answer;
}

// Flood fill from (0,0) over the 16x16 field, stopping at walls.
bool Reachable(int x, int y)
{
	bool seen[16][16] = {};
	int stack[256];
	int top = 0;
	stack[top++] = 0;
	seen[0][0] = true;
	while (top > 0)
	{
		int cell = stack[--top];
		int cx = cell % 16, cy = cell / 16;
		if (cx == x && cy == y)
			return true;
		const Direction dirs[] = { east, west, north, south };
		const int nx[] = { cx + 1, cx - 1, cx, cx };
		const int ny[] = { cy, cy, cy + 1, cy - 1 };
		for (int i = 0; i < 4; i++)
		{
			if (nx[i] < 0 || nx[i] > 15 || ny[i] < 0 || ny[i] > 15 || seen[nx[i]][ny[i]])
				continue;
			if (world().walls.count(wallAt(cx, cy, dirs[i])))
				continue;
			seen[nx[i]][ny[i]] = true;
			stack[top++] = ny[i] * 16 + nx[i];
		}
	}
	return false;
}

int GetCellCount(int x, int y)
{
	auto c = world().cells.find(std::make_pair(x, y));
	return c == world().cells.end() ? 0 : c->second;
}

void PutThings(int x, int y, int n)
{
	world().cells[std::make_pair(x, y)] += n;
	RobotWindow::Redraw();
}

void EmptyAllTheCells(int x1, int y1, int x2, int y2)
{
	for (int x = x1; x <= x2; x++)
		for (int y = y1; y <= y2; y++)
			world().cells.erase(std::make_pair(x, y));
	RobotWindow::Redraw();
}

// ANCHOR: follow
// The snake's tail: each robot steps into the cell the one in front has left.
void Follow(Robot &follower, int x, int y)
{
	if (follower.getX() == x && follower.getY() == y)
		return;
	if (follower.getY() < y)      follower.Turn(north);
	else if (follower.getY() > y) follower.Turn(south);
	else if (follower.getX() < x) follower.Turn(east);
	else                          follower.Turn(west);
	follower.Move();
}
// ANCHOR_END: follow
