// Robots on a walled 16 x 16 grid, as the Snake game uses them.
#pragma once
#include <string>

using std::string;

enum Direction { east, west, north, south };
enum Color { white, yellow, red, blue, green, purple, pink, orange };

class Robot
{
  public:
	Robot(int x, int y, Direction dir = east, int things = 0);
	~Robot();

	void Move(int distance = 1);
	bool Blocked();      // by a wall or another robot
	bool FacingWall();
	void Turn(Direction);
	Direction GetDirection();
	void Teleport(int x, int y, Direction);
	void Resurrect(int x, int y);
	bool IsAlive();      // a robot that crashed is stalled

	int getX() const;
	int getY() const;
	int backX();         // the cell behind
	int backY();

	bool CellEmpty();
	bool PickThing();
	bool PutThing();
	void PickAll();
	void PutAll(int n);
	int ThingsInBag();

	void SetColor(Color);
	void SetName(string);
	string GetName();
	void SetVisible(bool);
	bool IsVisible();

  private:
	string name;
	int xPos, yPos;
	Direction direction;
	Color color;
	int bag;
	bool stalled, visible;
	Robot *next, *prev;   // all robots, in a ring
	static Robot *list;

	friend struct RobotWindow;
};

void ShowMessage(string message);
void GetInput(string prompt, string &var);
int GetCellCount(int x, int y);
bool Reachable(int x, int y);   // can a robot get from (0,0) to this cell?
void PutThings(int x, int y, int count);
void EmptyAllTheCells(int x1, int y1, int x2, int y2);
void Follow(Robot &follower, int x, int y);   // one step towards a cell
