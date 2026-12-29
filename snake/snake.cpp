#include <string>
#include "platform.h"
#include "robots.h"
#include "util.h"

void PlaceThings();
void RobotMove(Robot &, Robot &, Robot &, Robot &, Robot &, Robot &,int &,int&);
void WaitForOpenDirection(Robot &);
void CheckLength(Robot &, Robot &, Robot &, Robot &, Robot &, Robot &,int &);
bool EndGame( Robot &, int &);

void game(Robot &head)
{
	int gamelevel=0;
	EmptyAllTheCells(0,0,15,15);
	head.Turn(east); 
	PlaceThings();
	Robot tail1(0,18,east,0);
	Robot tail2(1,18,east,0);
	Robot tail3(2,18,east,0);
	Robot tail4(3,18,east,0);
	Robot tail5(4,18,east,0);
	tail1.SetVisible(false);
	tail2.SetVisible(false);
	tail3.SetVisible(false);
	tail4.SetVisible(false);
	tail5.SetVisible(false);
	tail1.SetColor(pink);
	tail2.SetColor(pink);
	tail3.SetColor(pink);
	tail4.SetColor(pink);
	tail5.SetColor(pink);
	int lives=3; 
	while(!IsPressed(keyRightArrow))
	{
		Sleep(100);
	}
	while(!EndGame(head, lives))
	{
		CheckLength( head,tail1, tail2, tail3, tail4, tail5, gamelevel);
		RobotMove( head,tail1,tail2,tail3,tail4,tail5,lives,gamelevel);
		if(((head.getX()==0 || head.getX()==15)&&(head.getY()==0 || head.getY()==15))&& head.ThingsInBag()>=12 && head.IsAlive()
			&& GetCellCount(head.getX(), head.getY())==0)
		{
			head.PutAll(12);
		}
		else 
		{
			if(GetCellCount(head.getX(),head.getY())!=12)
			{
				gamelevel+=GetCellCount(head.getX(),head.getY());
				head.PickAll();
			}
		}		
		PlaceThings();
	}
	if(lives==0)
	{
		ShowMessage("You failed! Better next time, " + head.GetName());
	}
	else ShowMessage("Congratulations, " + head.GetName() + "! Have a good day!");
} 
void PlaceThings()
{
	RandGen r;
	int count=0;
	for(int i=0;i<256;i++)
	{
		if(GetCellCount(i%16,i/16)>0 && GetCellCount(i%16, i/16)!=12)
		{
			count++;
		}
	}
	for(int i=count; i<5; i++)
	{
		int cell=r.RandInt(0,255);
		int thing=r.RandInt(1,5);
		if((GetCellCount(cell%16, cell/16)==0) && (cell!=0 && cell!=15 && cell!=240 && cell!=255) && Reachable(cell%16, cell/16))
		{
			PutThings(cell%16, cell/16, thing);
		}
		else {i--;}
	}
}
void getDirection(Robot &head,Robot &tail1)
{
	if(IsPressed(keyLeftArrow))
	{
		if(head.GetDirection()!=east)
		{
			head.Turn(west);
		}
	}
	else if(IsPressed(keyUpArrow))
	{
		if(head.GetDirection()!=south)
		{
			head.Turn(north);
		}
	}
	else if(IsPressed(keyDownArrow))
	{
		if(head.GetDirection()!=north)
		{
			head.Turn(south);
		}
	}
	else if(IsPressed(keyRightArrow))
	{
		if(head.GetDirection()!=west)
		{
			head.Turn(east);
		}
	}
}
// After a crash there is no tail, so any direction is allowed, including back.
void WaitForOpenDirection(Robot &head)
{
	const int keys[]={keyLeftArrow, keyRightArrow, keyUpArrow, keyDownArrow};
	const Direction directions[]={west, east, north, south};
	for(int i=0;i<4;i++)
	{
		IsPressed(keys[i]); // drop a press left over from before the crash
	}
	while(true)
	{
		for(int i=0;i<4;i++)
		{
			if(IsPressed(keys[i]))
			{
				head.Turn(directions[i]);
				if(!head.Blocked())
				{
					return;
				}
			}
		}
		Sleep(50);
	}
}
void RobotMove(Robot &head,Robot &tail1, Robot &tail2, Robot &tail3, Robot &tail4, Robot &tail5,int &lives,int & gameLevel)
{
	if(!head.IsAlive())
	{
		gameLevel=0;
		lives--;
		tail1.Resurrect(0,18);
		tail1.SetVisible(false);
		tail2.Resurrect(1,18);
		tail2.SetVisible(false);
		tail3.Resurrect(2,18);
		tail3.SetVisible(false);
		tail4.Resurrect(3,18);
		tail4.SetVisible(false);
		tail5.Resurrect(4,18);
		tail5.SetVisible(false);
		ShowMessage("You failed! You have " + itoa(lives) +" lives left!" + (lives>0 ? " Press an arrow to continue." : ""));
		if(lives>0)
		{
			head.Resurrect(head.getX(), head.getY());
			WaitForOpenDirection(head);
		}
	}
	int delay=70*(6-(gameLevel/10));
	Sleep(delay>0 ? delay : 0); // negative would wrap to weeks on Windows
	if(head.IsAlive())
	{
		getDirection(head,tail1);
	}
	head.Move(); 
	if(gameLevel/10>=1)
	{
		Follow(tail1, head.backX(), head.backY());
	}
	if(gameLevel/10>=2)
	{
		Follow(tail2, tail1.backX(), tail1.backY());
	}
	if(gameLevel/10>=3)
	{
		Follow(tail3, tail2.backX(), tail2.backY());
	}
	if(gameLevel/10>=4)
	{
		Follow(tail4, tail3.backX(), tail3.backY());
	}
	if(gameLevel/10>=5)
	{
		Follow(tail5, tail4.backX(), tail4.backY());
	}
}
void CheckLength(Robot &robot, Robot &tail1, Robot &tail2,Robot &tail3,Robot &tail4,Robot &tail5,int & gamelevel)
{
	if(gamelevel>=10 && !(tail1.IsVisible()))
	{
		tail1.Teleport(robot.backX(),robot.backY(),robot.GetDirection());
	}
	if(gamelevel>=20 && !(tail2.IsVisible()))
	{
		tail2.Teleport(tail1.backX(),tail1.backY(),tail1.GetDirection());
	}
	if(gamelevel>=30 && !(tail3.IsVisible()))
	{
		tail3.Teleport(tail2.backX(),tail2.backY(),tail2.GetDirection());
	}
	if(gamelevel>=40 && !(tail4.IsVisible()))
	{
		tail4.Teleport(tail3.backX(),tail3.backY(),tail3.GetDirection());
	}
	if(gamelevel>=50 && !(tail5.IsVisible()))
	{
		tail5.Teleport(tail4.backX(),tail4.backY(),tail4.GetDirection());
	}
} 
bool EndGame(Robot &robot, int &lives)
{
	if(((robot.IsAlive()==true && lives>0
	&& GetCellCount(0,0)==12 && GetCellCount(0,15)==12 && GetCellCount(15,0)==12 && GetCellCount(15,15)==12)) || lives==0)
	{
		return true;
	}
	else return false;
}
int main()
{
	string name;
	GetInput("Please enter the name of your robot: ", name);
	Robot head(0,0,east,0);
	head.SetName(name);
	head.SetColor(pink);
	game(head);
	return 0;
}