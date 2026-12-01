#include <iostream>
#include <vector>

using namespace std;

class stats {
public:
	int ID = 0; //tile type
	int structure = 0; //strength bonus for structurally sound tiles
	int offense = 0; //attack power
	int defense = 0; //damage dealt to attackers when damage is taken
	int armor = 0; //reduces damage taken
	int function = 0; //improved functionality of a tile
	int speed = 0; //# of tiles this critter can move
	int store = 0; //energy storage
	int deathDMG = 0; //damage predator takes when eating this critter
	int sight = 0; //bonus sight
};

/*
* all tiles decrease speed by 1, unless otherwise stated
* function and structure are applied to the surrounding 8 tiles, unless otherwise stated
* food lasts for 5 steps and grants 5 energy per step

0 - empty tile
1 - flesh, +2 hp, +1 function
2 - bone, +4 hp, +1 external armor, +1 internal structure, -1 function
3 - spike, +structure+1 defense
4 - teeth, +structure+1 attack
5 - mover, +function+5 speed, 1 energy consumption
6 - stomach, +function+1 food slot
7 - eye, +function+1 sight, 1 energy consumption
8 - fat, +(2 * function)+10 energy store, -2 speed
9 - muscle, +structure+1 hp, +function+1 speed, 1 energy consumption
10 - heart, +function+5 hp, +2 function, 2 energy consumption
11 - brain, +1 function to muscle, eye, and stomach, 5 energy consumption
*/
class crittr {
public:
	int x, y;
	int atk;
	int def;
	int spd;
	int hp;
	int energy; //crittrs die at 0 energy
	int max_energy;
	int sight;
	int armor;
	int deathDMG;

	vector<int> stomach;
	vector<vector<stats>> body;

	crittr(int _x, int _y)
	{
		x = _x; y = _y;
		initialize();
	}
	crittr(const crittr& other)
	{

	}
	void operator=(const crittr& other)
	{

	}
	void initialize()
	{
		for (int i = 0; i < 5; i++)
		{
			for (int f = 0; f < 5; f++)
			{

			}
		}
	}
	void jumble()
	{
		for (int i = 0; i < 5; i++)
		{
			for (int f = 0; f < 5; f++)
			{

			}
		}
	}
};

class board {
public:
	int size;
	int count;

	vector<crittr> zoo;

	board(int s, int c)
	{
		size = s;
		count = c;
	}
	void populate()
	{

	}
	void repopulate()
	{

	}
	void step()
	{

	}
};

int main() {

}