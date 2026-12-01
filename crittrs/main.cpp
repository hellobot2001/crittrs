#include <iostream>
#include <vector>
#include <cmath>
#include <string>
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
5 - mover, +function+5 speed, 0.5 energy consumption
6 - stomach, +function+1 food slot
7 - eye, +(function+1)/2 internal sight, +function+1 external sight
8 - fat, +(2 * function)+10 energy store, -2 speed
9 - muscle, +structure+1 hp, +function+1 speed, 0.25 energy consumption
10 - heart, +function+3 hp, +2 function, 1 energy consumption
11 - brain, +1 function to muscle, eye, and stomach, 2 energy consumption
*/
bool query()
{
	char out;
	cout << endl << "y/n: ";
	cin >> out;
	if (out == 'y')
		return true;
	else if (out == 'n')
		return false;
	else
		return query();
}
string rgb(int r, int g, int b, string str)
{
	r = max(min(r, 255), 0);
	g = max(min(g, 255), 0);
	b = max(min(b, 255), 0);
	return "\033[0;38;2;" + to_string(r) + ";" + to_string(g) + ";" + to_string(b) + "m" + str + "\033[m";
}
bool query(string arg)
{
	char out;
	cout << arg << endl << "y/n: ";
	cin >> out;
	if (out == 'y')
		return true;
	else if (out == 'n')
		return false;
	else
		return query();
}
int intquery(string arg)
{
	int out;
	cout << arg << endl << "enter an integer: ";
	cin >> out;
	return out;
}
class crittr {
public:
	int generation = 0;
	int sx = 0;
	int sy = 0;
	int x = 0;
	int y = 0;
	int tx;
	int ty;
	int atk = 0;
	int def = 0;
	int spd = 0;
	int hp = 10; //crittrs die at 0 hp
	int maxhp = 10;
	int regen = 0;
	int energy = 40 * (size + 1); //crittrs die at 0 energy
	int max_energy = 40 * (size + 1);
	double sight = 1;
	double armor = 0;
	int deathDMG = 0;
	int size = rand() % 5; //tiles from center, 0 = 1 tiles^2, 1 = 9 tiles^2, 2 = 25 tiles^2, etc...
	double nrg_cons = 1; //energy consumed per step
	bool dead = false;
	const int mut = 10; //mutation chance, 1 = certain, higher = less likely
	int move = 0; //move progress, at 5 take one step
	int cd = 0;
	int mind = 0; //0 = hostile (hunt visible), 1 = passive (wander aimlessly), 2 = cowardly (flee from visible)

	int age = 0;
	double fitness = 0;
	int kills = 0;
	int disttravelled = 0;

	int r = rand() % 256;
	int g = rand() % 256;
	int b = rand() % 256;
	
	stats empty;

	bool view = false;

	vector<int> stomach = { };
	vector<vector<stats>> body;

	crittr()
	{
		mind = rand() % 3;
		body = vector<vector<stats>>((2 * size) + 1, vector<stats>((2 * size) + 1, stats()));
		empty.fake = true;
		initialize();
		calcStats();
	}
	//crittr(const crittr& other)
	//{
	//	(*this) = other;
	//}
	void operator=(const crittr& other)
	{
		stomach = { };
		body = other.body;
		x = sx;
		y = sy;
		atk = 0;
		def = 0;
		spd = 0;
		hp = 10;
		maxhp = 10;
		regen = 0;
		energy = 40 * (size + 1);
		max_energy = 40 * (size + 1);
		sight = 1;
		armor = 0;
		deathDMG = 0;
		size = other.size;
		nrg_cons = 1;
		dead = false;
		move = 0;
		cd = 0;
		age = 0;
		fitness = 0;
		kills = 0;
		disttravelled = 0;
		jumble();
		calcStats();
	}
	void setPos(int _x, int _y)
	{
		x = _x; y = _y;
	}
	stats& getTile(int i, int f)
	{
		if (i < 0 || i >= body.size() || f < 0 || f >= body.size())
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
		//1: clear current structure/function values
		resetMods();
		//2: structure and function pass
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
							if (getTile(x, y).ID == 9 || getTile(x, y).ID == 6 || getTile(x, y).ID == 5)
								getTile(x, y).function++;
				}
				else if (getTile(i, f).ID == 11)
				{
					for (int x = 0; x < (2 * size) + 1; x++)
						for (int y = 0; y < (2 * size) + 1; y++)
							if (getTile(x, y).ID == 5 || getTile(x, y).ID == 6 || getTile(x, y).ID == 7 || getTile(x, y).ID == 9)
								getTile(x, y).function++;
				}
		//3: main stats pass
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
					spd -= 0.5;
				}
				else if (getTile(i, f).ID == 3) // spike ^^
				{
					if (getNumEmpty(i, f) >= 3)
						def += getTile(i, f).structure + 1;
					else
						deathDMG += 1;
					spd -= 0.5;
				}
				else if (getTile(i, f).ID == 4) // tooth vv
				{
					if (getNumEmpty(i, f) >= 3)
						atk += getTile(i, f).structure + 2;
					else
						deathDMG += 1;
					spd -= 0.5;
				}
				else if (getTile(i, f).ID == 5) // mover ~~
				{
					spd += 7 + getTile(i, f).function;
					nrg_cons += 0.5;
				}
				else if (getTile(i, f).ID == 6) // stomach 66
				{
					for (int e = 0; e < 1 + (getTile(i, f).function / 2); e++)
						stomach.push_back(0);
					spd -= 0.5;
					max_energy += 2;
				}
				else if (getTile(i, f).ID == 7) // eye ()
				{
					if (getNumEmpty(i, f) >= 3)
						sight += 4 + (getTile(i, f).function);
					else
						sight += 2 + (getTile(i, f).function);
				}
				else if (getTile(i, f).ID == 8) // fat ░░
				{
					max_energy += 5 + (2 * getTile(i, f).function);
					spd -= 2;
				}
				else if (getTile(i, f).ID == 9) // muscle ▒▒
				{
					nrg_cons += 0.25;
					spd += 1 + (getTile(i, f).function / 2);
					maxhp += 1 + (getTile(i, f).structure / 2);
				}
				else if (getTile(i, f).ID == 10) // heart <3
				{
					nrg_cons++;
					spd--;
					maxhp += 3 + getTile(i, f).function;
					regen++;
				}
				else if (getTile(i, f).ID == 11) // brain @@
				{
					spd--;
					nrg_cons += 2;
				}
		hp = maxhp;
		energy = max_energy;
	}
	void grow()
	{
		int rx = 0;
		int ry = 0;
		int attempts = 0;
		int att = 0;
		while (attempts < size * size * 4 && att < 500)
		{
			rx = rand() % ((2 * size) + 1);
			ry = rand() % ((2 * size) + 1);
			if (getNumEmpty(rx, ry) < 9 && getTile(rx, ry).ID == 0 && !getTile(rx, ry).fake)
			{
				body[rx][ry].ID = (rand() % 11) + 1;
				break;
			}
			if (getTile(rx, ry).ID == 0 && !getTile(rx, ry).fake)
				attempts--;
			else
				attempts++;
			att++;
		}
		if (att >= 500)
		{
			cout << "hey! growing is taking too long!" << endl;
			int cnt = 0;
			for (int i = 0; i < body.size(); i++)
			{
				for (int f = 0; f < body.size(); f++)
					if (getTile(i, f).ID != 0)
					{
						cnt++; break;
					}
				if (cnt != 0)
					break;
			}
			if (cnt == 0)
			{
				int rx = rand() % body.size();
				int ry = rand() % body.size();
				getTile(rx, ry).ID = (rand() % 11) + 1;
			}
		}
	}
	void regrow()
	{
		int rx = 0;
		int ry = 0;
		int attempts = 0;
		int att = 0;
		while (attempts < size * size * 4 && att < 500)
		{
			rx = rand() % ((2 * size) + 1);
			ry = rand() % ((2 * size) + 1);
			if (getTile(rx, ry).ID > 0 && !getTile(rx, ry).fake)
			{
				body[rx][ry].ID = (rand() % 11) + 1;
				break;
			}
			attempts++;
			att++;
		}
		if (att >= 500)
			cout << "hey! regrowing is taking too long!" << endl;
	}
	void remove()
	{
		int rx = 0;
		int ry = 0;
		int attempts = 0;
		int att = 0;
		while (attempts < size * size * 4 && att < 500)
		{
			rx = rand() % ((2 * size) + 1);
			ry = rand() % ((2 * size) + 1);
			if (getTile(rx, ry).ID > 0 && !getTile(rx, ry).fake)
			{
				body[rx][ry].ID = 0;
				break;
			}
			attempts++;
			att++;
		}
		if (att >= 500)
			cout << "hey! removing is taking too long!" << endl;
	}
	void initialize()
	{
		body[size][size].ID = (rand() % 11) + 1;
		for (int i = 0; i < (rand() % 10) + (size * 2); i++)
			grow();
	}
	void jumble()
	{
		double fmut = max(1.0, (mut / max(1.0, size)));
		if (rand() % (int)(fmut * 1) == 0)
			grow();
		if (rand() % (int)(fmut * 2) == 0)
			regrow();
		if (rand() % (int)(fmut * 4) == 0)
			remove();
		if (rand() % (int)(fmut * 2) == 0)
			sx += (rand() % 3) - 1;
		if (rand() % (int)(fmut * 2) == 0)
			sy += (rand() % 3) - 1;
		if (rand() % (int)(fmut * 4) == 0)
			mind = rand() % 3;
		if (rand() % (int)(fmut * 8) == 0)
			size += (rand() % 3) - 1;
		size = max(0, size);
		if (body.size() > (2 * size) + 1)
		{
			vector<vector<stats>> newbody = vector<vector<stats>>((2 * size) + 1, vector<stats>((2 * size) + 1, stats()));
			for (int i = 0; i < (2 * size) + 1; i++)
			{
				for (int f = 0; f < (2 * size) + 1; f++)
					newbody[i][f] = body[i + 1][f + 1];
			}
			body = newbody;
		}
		else if ((2 * size) + 1 > body.size())
		{
			vector<vector<stats>> newbody = vector<vector<stats>>((2 * size) + 1, vector<stats>((2 * size) + 1, stats()));
			for (int i = 0; i < body.size(); i++)
			{
				for (int f = 0; f < body.size(); f++)
					newbody[i + 1][f + 1] = body[i][f];
			}
			body = newbody;
		}
	}
	void print()
	{
		cout << "\033[2J\033[1;1H";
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
				cout << rgb(r, g, b, out);
			}
			cout << endl;
		}
		cout << "this crittr has an area of " << (4 * size * size) + (4 * size) + 1 << "." << endl;
		cout << "attack: " << atk << endl << "defense: " << def << endl << "speed: " << spd << endl << "energy used per turn: " << nrg_cons << endl << "health: " << hp << "/" << maxhp << ", +" << regen << " in " << cd << " turns." << endl << "energy: " << energy << "/" << max_energy << endl;
		if (mind == 0)
			cout << "this crittr hunts others." << endl;
		else if (mind == 1)
			cout << "this crittr wanders aimlessly." << endl;
		else if (mind == 2)
			cout << "this critter runs from others." << endl;
		else
			cout << "I have genuinely no clue what this crittr does, I didn't program this in." << endl;
		cout << "I am at (" << x << ", " << y << "), and ";
		if (view)
			cout << "I saw something at (" << tx << ", " << ty << ")!" << endl;
		else
			cout << "I am heading to (" << tx << ", " << ty << ")..." << endl;
		cout << "hunger state: ";
		for (int i = 0; i < stomach.size(); i++)
			cout << stomach[i] << " ";
		cout << endl << "fitness: " << fitness << ", due to an age of " << age << ", a kill count of " << kills << " and " << disttravelled << " tiles traveled." << endl;
		cout << "I am from generation " << generation << "." << endl;
		char k; cin >> k;
	}
	void hurt(int dmg)
	{
		if (dmg > 0)
		{
			cd = 2;
			hp -= dmg;
		}
	}
	void combat(vector<crittr>& zoo)
	{
		for(int i = 0; i < zoo.size(); i++)
			if (zoo[i].x == tx && zoo[i].y == ty && !zoo[i].dead)
			{
				zoo[i].hurt(atk - zoo[i].armor);
				if (zoo[i].hp <= 0 && !zoo[i].dead)
				{
					hurt(zoo[i].deathDMG);
					for (int f = 0; f < stomach.size(); f++)
						if (stomach[f] == 0)
						{
							stomach[f] = 5;
							break;
						}
					kills++;
					zoo[i].dead = true;
				}
				else
				{
					hurt(zoo[i].def - armor);
					if (hp <= 0 && !dead)
					{
						zoo[i].hurt(deathDMG);
						for (int f = 0; f < zoo[i].stomach.size(); f++)
							if (zoo[i].stomach[f] == 0)
							{
								zoo[i].stomach[f] = 5;
								break;
							}
						zoo[i].kills++;
						dead = true;
					}
				}
			}
	}
	void walk(vector<crittr>& zoo, int size)
	{
		int dx[] = { -1, 1, 0, 0 };
		int dy[] = { 0, 0, -1, 1 };
		int bdx = tx - x;
		int bdy = ty - y;
		int bd = (bdx * bdx) + (bdy * bdy);
		int min = -1;
		int minv = -1;
		int max = -1;
		int maxv = -1;
		for (int i = 0; i < 4; i++)
		{
			int rx = x + dx[i];
			int ry = y + dy[i];
			int rdx = tx - rx;
			int rdy = ty - ry;
			int rd = (rdx * rdx) + (rdy * rdy);
			if (rx >= 0 && rx < size && ry >= 0 && ry < size)
			{
				if (rd < minv || (minv == -1 && bd > rd))
				{
					min = i;
					minv = rd;
				}
				if (rd > maxv || (maxv == -1 && bd < rd))
				{
					max = i;
					maxv = rd;
				}
			}
		}
		if (view && x + dx[min] == tx && y + dy[min] == ty)
			combat(zoo);
		else if (min >= 0 && (mind != 2 || !view))
		{
			x += dx[min];
			y += dy[min];
			disttravelled++;
		}
		else if (max >= 0)
		{
			x += dx[max];
			y += dy[max];
			disttravelled++;
		}
	}
	void target(int size)
	{
		int mult = (rand() % 3) - 1;
		int maxdist = max(0, ceil(spd / 5.0) + 1);
		if (maxdist > 0)
		{
			tx = max(0, min(size, x + (mult * (rand() % maxdist))));
			ty = max(0, min(size, y + (mult * (rand() % maxdist))));
		}
		else
		{
			tx = x;
			ty = y;
		}
	}
	void act(vector<crittr>& zoo, int size)
	{
		view = false;
		for (int i = 0; i < zoo.size(); i++)
		{
			int dx = zoo[i].x - x;
			int dy = zoo[i].y - y;
			if ((dx * dx) + (dy * dy) <= sight * sight && !zoo[i].dead && (dx * dx) + (dy * dy) != 0)
			{
				if (mind != 1)
				{
					view = true;
					tx = zoo[i].x; ty = zoo[i].y;
				}
			}
		}
		if (x == tx && y == ty && !view)
		{
			target(size);
		}
		walk(zoo, size);
	}
	void step(vector<crittr>& zoo, int size)
	{
		if (energy <= 0 || hp <= 0)
			dead = true;
		if (!dead)
		{
			age++;
			energy -= nrg_cons;
			for (int i = 0; i < stomach.size(); i++)
				if (stomach[i] > 0 && energy < max_energy)
				{
					stomach[i]--; 
					if (energy <= max_energy - 5)
						energy += 20;
					else
						energy = max_energy;
				}
			move += max(0, spd);
			for (int i = 0; i < move / 5; i++)
				if (!dead)
					act(zoo, size);
			move %= 5;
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
	int seed;
	int generation = 0;
	vector<crittr> zoo;

	int cx, cy;

	int ff = 0;
	int tf = 0;
	int df = 0;
	int mf = 0;

	int tl = 0;
	int tk = 0;
	int td = 0;

	bool skip = false;
	bool control = false;
	bool out2 = false;
	bool pmult = true;

	board(int s, int c, bool idk) // s must be positive, c must be even
	{
		cout << "enter seed: ";
		cin >> seed;
		srand(seed);
		size = s;
		cx = s / 2;
		cy = s / 2;
		for (int i = 0; i < c; i++)
		{
			zoo.push_back(crittr());
		}
		for (int i = 0; i < c; i++)
		{
			zoo[i].sx = rand() % size;
			zoo[i].sy = rand() % size;
			zoo[i].x = zoo[i].sx;
			zoo[i].y = zoo[i].sy;
			zoo[i].target(size);
		}
		cout << "generation " << generation << endl;
		if (query("display all crittrs? there are " + to_string(zoo.size()) + " of them."))
		{
			for (int i = 0; i < zoo.size(); i++)
			{
				zoo[i].print();
			}
		}
		if (query("skip rendering of simulation for this generation?"))
		{
			skip = true;
			ff = intquery("how many generations to skip?");
		}
	}
	board(int s, int c) // s must be positive, c must be even
	{
		size = s;
		cx = s / 2;
		cy = s / 2;
		for (int i = 0; i < c; i++)
		{
			zoo.push_back(crittr());
		}
		for (int i = 0; i < c; i++)
		{
			zoo[i].sx = rand() % size;
			zoo[i].sy = rand() % size;
			zoo[i].x = zoo[i].sx;
			zoo[i].y = zoo[i].sy;
			zoo[i].target(size);
		}
	}
	void rank()
	{
		for (int i = 0; i < zoo.size(); i++)
		{
			zoo[i].fitness = ((zoo[i].disttravelled) + zoo[i].age) * sqrt(1 + zoo[i].kills);
			if (!zoo[i].dead)
				zoo[i].fitness *= 2;
		}
	}
	void rejuvinate()
	{
		int max = 0;
		for (int f = 0; f < zoo.size(); f++)
		{
			if (zoo[f].fitness > zoo[max].fitness)
				max = f;
		}
		vector<int> IDs;
		IDs.push_back(max);
		for (int i = 0; i < zoo.size() - 1; i++)
		{
			max = IDs[i];
			int newmax = 0;
			for (int f = 0; f < zoo.size(); f++)
			{
				if (zoo[f].fitness < zoo[max].fitness)
				{
					newmax = f;
					break;
				}
			}
			for (int f = 0; f < zoo.size(); f++)
			{
				bool bwe = true;
				for (int e = 0; e < IDs.size(); e++)
				{
					if (IDs[e] == f)
						bwe = false;
				}
				if (zoo[f].fitness <= zoo[max].fitness && zoo[f].fitness > zoo[newmax].fitness && bwe)
				{
					newmax = f;
				}
			}
			IDs.push_back(newmax);
		}
		if (!skip && ff <= 0)
		{
			if (query("display all crittrs in order of fitness? there are " + to_string(zoo.size()) + " of them."))
			{
				for (int i = 0; i < zoo.size(); i++)
				{
					zoo[IDs[i]].print();
				}
			}
		}
		for (int i = 0; i < zoo.size(); i++)
		{
			zoo[i].hp = zoo[i].maxhp;
			zoo[i].energy = zoo[i].max_energy;
			zoo[i].dead = false;
			zoo[i].stomach = vector<int>(zoo[i].stomach.size(), 0);
			zoo[i].view = false;
			zoo[i].target(size);
		}
		int cnt = 0;
		while (cnt < zoo.size() / 2)
		{
			int ri = rand() % zoo.size();
			if (rand() % zoo.size() <= ri)
			{
				cnt++;
				zoo[IDs[ri]].dead = true;
			}
		}
	}
	void repopulate()
	{
		int live = -1;
		int cnt = 0;
		for (int i = 0; i < zoo.size(); i++)
		{
			if (zoo[i].dead)
				for (int f = live + 1; f < zoo.size(); f++)
				{
					cnt++;
					if (!zoo[f].dead)
					{
						zoo[i] = zoo[f];
						zoo[i].generation = generation;
						live = f;
						break;
					}
				}
		}
		if (cnt >= zoo.size() * zoo.size())
			cout << "hey! repopulation is taking too long!" << endl;
		for (int i = 0; i < zoo.size(); i++)
		{
			zoo[i].sx = max(0, min(size - 1, zoo[i].sx));
			zoo[i].sy = max(0, min(size - 1, zoo[i].sy));
		}
	}
	bool step()
	{
		bool out = out2;
		tl++;
		int cnt = 0;
		for (int i = 0; i < zoo.size(); i++)
			if (!zoo[i].dead)
				cnt++;
		if (!control)
		{
			for (int i = 0; i < zoo.size(); i++)
				zoo[i].step(zoo, size);
		}
		if (!skip && ff <= 0)
		{
			print();
			cout << "q to toggle crittr picker, wasd to move picker, e to pick crittr, p to start again: ";
			char k; cin >> k;
			if (k == 'q')
			{
				control = !control;
				cx = size / 2;
				cy = size / 2;
			}
			else if (k == 'w' && cx > 0)
				cx--;
			else if (k == 's' && cx < size - 1)
				cx++;
			else if (k == 'a' && cy > 0)
				cy--;
			else if (k == 'd' && cy < size - 1)
				cy++;
			else if (k == 'e' && control)
			{
				for (int i = 0; i < zoo.size(); i++)
				{
					if (zoo[i].x == cx && zoo[i].y == cy)
						zoo[i].print();
				}
			}
			else if (k == 'p')
				out = true;
		}
		if (cnt <= 1)
		{
			control = false;
			generation++;
			rank();
			rejuvinate();
			repopulate();
			for (int i = 0; i < zoo.size(); i++)
			{
				zoo[i].x = zoo[i].sx;
				zoo[i].y = zoo[i].sy;
			}
			ff--;
			for (int i = 0; i < zoo.size(); i++)
			{
				tk += zoo[i].kills;
				td += zoo[i].disttravelled;
				zoo[i].hp = zoo[i].maxhp;
				zoo[i].dead = false;
				zoo[i].age = 0;
				zoo[i].kills = 0;
				zoo[i].disttravelled = 0;
			}
			if (ff <= 0)
			{
				skip = false;
				cout << "generation " << generation << endl;
				if (query("display all crittrs? there are " + to_string(zoo.size()) + " of them."))
				{
					for (int i = 0; i < zoo.size(); i++)
					{
						zoo[i].print();
					}
				}
				if (query("skip rendering of simulation for this generation?"))
				{
					skip = true;
					ff = intquery("how many generations to skip?");
					mf = ff;
				}
				else if (query("restart?"))
					if (query("are you sure?"))
						out = true;
			}
			if (ff > 0)
			{
				double mult = 1;
				if (tf == ff || tf == 0)
					mult = 1 - pow(0.1, max(1, log10(ff) - 2.5));

				if (tf == 0 && ff > 10)
				{
					tf = ff * mult;
					df = ff - tf;
				}
				else if (tf == ff)
				{
					tf = tf * mult;
					df = ff - tf;
					if (df > 19 && pmult)
					cout << endl << "seed " << seed << " gen " << generation << endl << rgb(255, 0, 0, "avg round length = ") << tl / (double)generation << endl << rgb(0, 255, 0, "avg kills = ") << tk / (double)generation << endl << rgb(0, 0, 255, "avg dist traveled = ") << td / (double)generation << endl;
				}
			}
		}
		return out;
	}
	void print()
	{
		cout << "\033[2J\033[1;1H";
		vector<vector<string>> out(size, vector<string>(size, "  "));
		for (int i = 0; i < zoo.size(); i++)
		{
			if (!zoo[i].dead)
			{
				out[zoo[i].x][zoo[i].y] = rgb(zoo[i].r, zoo[i].g, zoo[i].b, "CT");
			}
			else if (out[zoo[i].x][zoo[i].y] == "  ")
				out[zoo[i].x][zoo[i].y] = rgb(200, 200, 255, "XX");
				
		}
		for (int i = 0; i < size + 1; i++)
			cout << "██";
		cout << " Y" << endl;
		for (int i = 0; i < size; i++)
		{
			cout << "██";
			for (int f = 0; f < size; f++)
			{
				if (!control || (i == cx && f == cy) || (i != cx && f != cy))
					cout << out[i][f];
				else if (i == cx)
					cout << "==";
				else if (f == cy)
					cout << "||";
			}
			cout << "██" << endl;
		}
		cout << "X ";
		for (int i = 1; i < size + 2; i++)
			cout << "██";
		cout << endl;
	}
};

int main() {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif
	while (true)
	{
		if (query("quickly simulate multiple instances? this may be slightly innaccurate for some values."))
		{
			int a = intquery("first seed ");
			int bb = intquery("number of generations per instance ");
			int c = intquery("number of instances ");
			for (int i = a; i < a + c; i++)
			{
				cout << endl << endl << "seed: " << i << endl << endl;
				board b(32, 64);
				b.seed = i;
				b.ff = bb + 1;
				b.pmult = false;
				b.skip = true;
				while (b.ff > 1)
					if (b.step())
						break;
				cout << endl << "seed " << b.seed << " gen " << bb << endl << rgb(255, 0, 0, "avg round length = ") << b.tl / (double)bb << endl << rgb(0, 255, 0, "avg kills = ") << b.tk / (double)bb << endl << rgb(0, 0, 255, "avg dist traveled = ") << b.td / (double)bb << endl;

			}
		}
		else
		{
			board b(32, 64, true);
			while (true)
				if (b.step())
					break;
		}
	}
}
//todo: make a menu that's easier to interact with