#include "Display.h"
#include "Config.h"
#include "Random.h"
#include "Spawning.h"
#include "Simulation.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>


const int frame_every_ticks = 10;	// Draw a frame every 10 ticks = 1 simulated second
const int frame_delay_ms = 50;	// Real-time pause between frames: bigger = slower

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

/*Clears the console screen before drawing the next simulation frame.
Windows uses the "cls" command, while Linux and macOS use "clear".
The _WIN32 preprocessor check selects the appropriate command depending on the operating system the program is compiled for.
*/

void clearScreen()
{
#ifdef _WIN32
	std::system("cls");
#else
	std::system("clear");
#endif 
}

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------


// Number of cars on every street
std::vector<int> carsPerStreet(const Network& net, const World& world)
{
	std::vector<int> counts(net.streets.size(), 0);
	for (const Vehicle& c : world.cars)
		if (c.active) ++counts[c.street];
	return counts;
}

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------


// How many cars are in each cell of every street
std::vector<std::vector<int>> carsOnStreets(const Network& net, const World& world)		// How many cars are in each cell of every street
{
	std::vector<std::vector<int>> cells(net.streets.size());
	for (size_t i = 0; i < net.streets.size(); ++i)	// One cell per drawn character
		cells[i].assign(isHorizontalStreet(net.streets[i]) ? link_len : link_rows, 0);

	for (const Vehicle& c : world.cars)
	{
		if (!c.active) continue;
		const Street& st = net.streets[c.street];
		int n = (int)cells[c.street].size();
		int cell = (int)(c.x / st.length_m * n);	// How far along the street is the car
		if (cell > n - 1) cell = n - 1;
		if (cell < 0) cell = 0;
		if (st.to < st.from) cell = n - 1 - cell;	// Streets going left or up are drawn the other way round
		++cells[c.street][cell];
	}

	return cells;
}

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

// Runs a simulation and draws the map with the number of cars on every street
void watchSimulation(const Network& net, double ratePerMinute, int seed, int totalTicks)
{
	rng.seed(seed);
	World world = makeWorld(ratePerMinute);

	for (int tick = 0; tick < totalTicks; ++tick)
	{
		simulateTick(net, world, tick);
		if (tick % frame_every_ticks != 0) continue;

		clearScreen();
		net.printMap(carsOnStreets(net, world));
		std::printf("\nTime: %.0f s | Cars on road: %zu | Arrived: %d | Missed spawns: %d | Collisions: %zu\n",
			tick * tick_s, world.cars.size(), world.arrived, world.missedSpawns, world.collisions.size());
		std::this_thread::sleep_for(std::chrono::milliseconds(frame_delay_ms));
	}
}