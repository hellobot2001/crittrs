#include <iostream>
#include <vector>
#include <cmath>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

class stats {
public:
	int ID = 0; //tile type
	int structure = 0; //strength bonus for structurally sound tiles
	int function = 0; //improved functionality of a tile
	bool fake = false;
};

/*
* all tiles decrease speed by 1, unless otherwise stated
* function and structure are applied to the surrounding 8 tiles, unless otherwise stated
* external = >=3 empty neighbors, internal = 0 empty neighbors
* food lasts for 5 steps and grants 5 energy per step

0 - empty tile
1 - flesh, +2 hp, +1 function
2 - bone, +structure+1 hp, +0.5 external armor, +1 structure, -1 function
3 - spike, +structure+1 defense
4 - teeth, +structure+1 attack
5 - mover, +function+5 speed, 1 energy consumption
6 - stomach, +function+1 food slot
7 - eye, +(function+1)/2 internal sight, +function+1 external sight, 0.5 energy consumption
8 - fat, +(2 * function)+10 energy store, -2 speed
9 - muscle, +structure+1 hp, +function+1 speed, 0.5 energy consumption
10 - heart, +function+3 hp, +2 function, 2 energy consumption
11 - brain, +1 function to muscle, eye, and stomach, 5 energy consumption
*/

class crittr {
public:
	int x = 0;
	int y = 0;
	int tx;
	int ty;
	int atk = 0;
	int def = 0;
	int spd = 5;
	int hp = 10; //crittrs die at 0 hp
	int maxhp = 10;
	int regen = 0;
	int energy = 20; //crittrs die at 0 energy
	int max_energy = 20;
	double sight = 1;
	double armor = 0;
	int deathDMG = 0;
	int size = 2; //tiles from center, 0 = 1 tiles^2, 1 = 9 tiles^2, 2 = 25 tiles^2, etc...
	double nrg_cons = 1; //energy consumed per step
	bool dead = false;
	const int mut = 16; //mutation chance, 1 = certain, higher = less likely
	int move = 0; //move progress, at 5 take one step
	int cd = 0;
	int mind = 0; //0 = hostile (hunt visible), 1 = passive (wander aimlessly), 2 = cowardly (flee from visible)
	
	stats empty;

	vector<int> stomach = { 0 };
	vector<vector<stats>> body;

	crittr()
	{
		mind = rand() % 3;
		body = vector<vector<stats>>((2 * size) + 1, vector<stats>((2 * size) + 1, stats()));
		empty.fake = true;
		initialize();
		calcStats();
	}
	crittr(const crittr& other)
	{
		stomach = { 0 };
		body = other.body;
		jumble();
		resetMods();
		x = 0;
		y = 0;
		atk = 0;
		def = 0;
		spd = 5;
		hp = 10;
		maxhp = 10;
		regen = 0;
		energy = 20;
		max_energy = 20;
		sight = 1;
		armor = 0;
		deathDMG = 0;
		size = 2;
		nrg_cons = 1;
		dead = false;
		move = 0;
		cd = 0;
		calcStats();
	}
	void operator=(const crittr& other)
	{
		stomach = { 0 };
		body = other.body;
		jumble();
		resetMods();
		x = 0;
		y = 0;
		atk = 0;
		def = 0;
		spd = 5;
		hp = 10;
		maxhp = 10;
		regen = 0;
		energy = 20;
		max_energy = 20;
		sight = 1;
		armor = 0;
		deathDMG = 0;
		size = 2;
		nrg_cons = 1;
		dead = false;
		move = 0;
		cd = 0;
		calcStats();
	}
	void setPos(int _x, int _y)
	{
		x = _x; y = _y;
	}
	stats& getTile(int i, int f)
	{
		if (i < 0 || i >= (2 * size) + 1 || f < 0 || f >= (2 * size) + 1)
			return empty;
		return body[i][f];
	}
	int getNumEmpty(int x, int y)
	{
		int out = 0;
		for (int i = 0; i < 3; i++)
			for (int f = 0; f < 3; f++)
				if (getTile(x + i - 1, y + f - 1).ID == 0)
					out++;
		return out;
	}
	void addFunc(int fu, int x, int y)
	{
		for (int i = 0; i < 3; i++)
			for (int f = 0; f < 3; f++)
				getTile(x + i - 1, y + f - 1).function += fu;
	}
	void addStruc(int s, int x, int y)
	{
		for (int i = 0; i < 3; i++)
			for (int f = 0; f < 3; f++)
				getTile(x + i - 1, y + f - 1).structure += s;
	}
	void resetMods()
	{
		for (int i = 0; i < (2 * size) + 1; i++)
			for (int f = 0; f < (2 * size) + 1; f++)
			{
				body[i][f].function = 0;
				body[i][f].structure = 0;
			}
	}
	void calcStats()
	{
		//1: structure and function pass
		for (int i = 0; i < (2 * size) + 1; i++)
			for (int f = 0; f < (2 * size) + 1; f++)
				if (getTile(i, f).ID == 1)
					addFunc(1, i, f);
				else if (getTile(i, f).ID == 2)
				{
					addStruc(1, i, f);
					addFunc(-1, i, f);
				}
				else if (getTile(i, f).ID == 10)
				{
					addFunc(1, i, f);
					for (int x = 0; x < (2 * size) + 1; x++)
						for (int y = 0; y < (2 * size) + 1; y++)
							if (getTile(x, y).ID == 6 || getTile(x, y).ID == 5)
								getTile(x, y).function++;
				}
				else if (getTile(i, f).ID == 11)
				{
					for (int x = 0; x < (2 * size) + 1; x++)
						for (int y = 0; y < (2 * size) + 1; y++)
							if (getTile(x, y).ID == 7 || getTile(x, y).ID == 9)
								getTile(x, y).function++;
				}
		//2: main stats pass
		for (int i = 0; i < (2 * size) + 1; i++)
			for (int f = 0; f < (2 * size) + 1; f++)
				if (getTile(i, f).ID == 1) // flesh ▓▓
				{
					maxhp += 2;
					spd--;
				}
				else if (getTile(i, f).ID == 2) // bone ██
				{
					maxhp += 1 + getTile(i, f).structure;
					if (getNumEmpty(i, f) >= 3)
						armor += 0.5;
					spd--;
				}
				else if (getTile(i, f).ID == 3) // spike ^^
				{
					if (getNumEmpty(i, f) >= 3)
						def += getTile(i, f).structure + 1;
					else
						deathDMG += 1;
					spd--;
				}
				else if (getTile(i, f).ID == 4) // tooth vv
				{
					if (getNumEmpty(i, f) >= 3)
						atk += getTile(i, f).structure + 1;
					else
						deathDMG += 1;
					spd--;
				}
				else if (getTile(i, f).ID == 5) // mover ~~
				{
					spd += 5 + getTile(i, f).function;
					nrg_cons++;
				}
				else if (getTile(i, f).ID == 6) // stomach 66
				{
					for (int e = 0; e < 1 + (getTile(i, f).function / 2); e++)
						stomach.push_back(0);
					spd--;
				}
				else if (getTile(i, f).ID == 7) // eye ()
				{
					if (getNumEmpty(i, f) >= 3)
						sight += 1 + (getTile(i, f).function / 2);
					else
						sight += 0.5 + (getTile(i, f).function / 4);
					spd--;
					nrg_cons += 0.5;
				}
				else if (getTile(i, f).ID == 8) // fat ░░
				{
					max_energy += 10 + (2 * getTile(i, f).function);
					spd -= 2;
				}
				else if (getTile(i, f).ID == 9) // muscle ▒▒
				{
					nrg_cons += 0.5;
					spd += 1 + (getTile(i, f).function / 2);
					maxhp += 1 + (getTile(i, f).structure / 2);
				}
				else if (getTile(i, f).ID == 10) // heart <3
				{
					nrg_cons += 2;
					spd--;
					maxhp += 3 + getTile(i, f).function;
					regen++;
				}
				else if (getTile(i, f).ID == 11) // brain @@
				{
					spd--;
					nrg_cons++;
				}
		hp = maxhp;
	}
	void grow()
	{
		int rx = 0;
		int ry = 0;
		int attempts = 0;
		while (attempts < 25)
		{
			rx = rand() % ((2 * size) + 1);
			ry = rand() % ((2 * size) + 1);
			if (getNumEmpty(rx, ry) > 0 && getTile(rx, ry).ID == 0 && !getTile(rx, ry).fake)
			{
				body[rx][ry].ID = (rand() % 11) + 1;
				break;
			}
			attempts++;
		}
	}
	void regrow()
	{
		int rx = 0;
		int ry = 0;
		int attempts = 0;
		while (attempts < 25)
		{
			rx = rand() % ((2 * size) + 1);
			ry = rand() % ((2 * size) + 1);
			if (getNumEmpty(rx, ry) > 0 && getTile(rx, ry).ID > 0 && !getTile(rx, ry).fake)
			{
				body[rx][ry].ID = (rand() % 11) + 1;
				break;
			}
			attempts++;
		}
	}
	void remove()
	{
		int rx = 0;
		int ry = 0;
		int attempts = 0;
		while (attempts < 25)
		{
			rx = rand() % ((2 * size) + 1);
			ry = rand() % ((2 * size) + 1);
			if (getNumEmpty(rx, ry) > 0 && getTile(rx, ry).ID > 0 && !getTile(rx, ry).fake)
			{
				body[rx][ry].ID = 0;
				break;
			}
			attempts++;
		}
	}
	void initialize()
	{
		body[size][size].ID = (rand() % 11) + 1;
		for (int i = 0; i < (rand() % 10) + 2; i++)
			grow();
	}
	void jumble()
	{
		if (rand() % mut == 1)
			grow();
		if (rand() % mut == 1)
			regrow();
		if (rand() % (mut * 2) == 1)
			remove();
		if (rand() % (max(1, mut / 2)) == 1)
			mind = rand() % 3;
	}
	void print()
	{
		cout << "empty: '  ' flesh: '▓▓' bone: '██' spike: '^^' tooth: 'vv' mover: '~~' stomach: '66' eye: '()' fat: '░░' muscle: '▒▒' heart: '<3' brain: '@@'" << endl;
		for (int i = 0; i < (2 * size) + 1; i++)
		{
			for (int f = 0; f < (2 * size) + 1; f++)
			{
				int ID = getTile(i, f).ID;
				string out;
				if (ID == 0)
					out = "  ";
				else if (ID == 1)
					out = "▓▓";
				else if (ID == 2)
					out = "██";
				else if (ID == 3)
					out = "^^";
				else if (ID == 4)
					out = "vv";
				else if (ID == 5)
					out = "~~";
				else if (ID == 6)
					out = "66";
				else if (ID == 7)
					out = "()";
				else if (ID == 8)
					out = "░░";
				else if (ID == 9)
					out = "▒▒";
				else if (ID == 10)
					out = "<3";
				else if (ID == 11)
					out = "@@";
				else
					out = "!!";
				cout << out;
			}
			cout << endl;
		}
		cout << "attack: " << atk << endl << "defense: " << def << endl << "speed: " << spd << endl << "energy used per turn: " << nrg_cons << endl << "health: " << hp << "/" << maxhp << ", +" << regen << " in " << cd << " turns." << endl << "energy: " << energy << "/" << max_energy << endl;
		if (mind == 0)
			cout << "this crittr hunts others." << endl;
		else if (mind == 1)
			cout << "this crittr wanders aimlessly." << endl;
		else if (mind == 2)
			cout << "this critter runs from others." << endl;
		else
			cout << "I have genuinely no clue what this crittr does, I didn't program this in." << endl;
	}
	void step(vector<crittr> zoo)
	{
		if (energy = 0 || hp == 0)
			dead = true;
		if (!dead)
		{
			energy -= nrg_cons;
			for (int i = 0; i < stomach.size(); i++)
				if (stomach[i] > 0)
				{
					stomach[i]--; 
					if (energy <= max_energy - 5)
						energy += 5;
					else
						energy = max_energy;
				}
			move += max(0, spd);

			if (cd > 0)
				cd--;
			else
			{
				if (hp <= maxhp - regen)
					hp += regen;
				else
					hp = maxhp;
			}
		}
	}
};

class board {
public:
	int size;

	vector<crittr> zoo;

	board(int s, int c)
	{
		size = s;
		for (int i = 0; i < c; i++)
			zoo.push_back(crittr());
	}
	void repopulate()
	{
		int live = -1;
		for (int i = 0; i < zoo.size(); i++)
			if (zoo[i].dead)
				for (int f = live + 1; f < zoo.size(); f++)
					if (!zoo[f].dead)
						zoo[i] = zoo[f];
	}
	void step()
	{

	}
};

int main() {
	srand(time(0));
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif
	crittr c;
	crittr c2;
	c.print();
	char k;
	cin >> k;
	c2.print();
	cin >> k;
	while (true)
	{
		cout << "\033[2J\033[1;1H";
		c2 = c2;
		c2.print();
		cin >> k;
	}
}