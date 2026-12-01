/* The start of the actual project. First is the road network*/

#include <cstdio>
#include <string>
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <set>







#include "Config.h"
#include "Network.h"
#include "Routing.h"
#include "Random.h"
#include "World.h"
#include "Spawning.h"
#include "Movement.h"
#include "Collisions.h"
#include "Simulation.h"















bool routeIs(const Network& net, int from, int to, const std::vector<int>& expectedNodes, long expectedSeconds)
{
	Route r = findRoute(net, from, to);
	std::vector<int> nodes = { from };                        // The intersections that the route passes, starting at the origin
	for (int idx : r.streetIdx) nodes.push_back(net.streets[idx].to);   // Each street adds the intersection which it leads to
	return nodes == expectedNodes && std::lround(r.cost_s) == expectedSeconds;
}

const int crash_ticks = 50;	// Crashed cars stay staatiosnary for 5 seconds







//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

// FR5 - Time Steps



// Number of cars on every street
std::vector<int> carsPerStreet(const Network& net, const World& world)
{
	std::vector<int> counts(net.streets.size(), 0);
	for (const Vehicle& c : world.cars)
		if (c.active) ++counts[c.street];
	return counts;
}

// How many cars are in each cell of every street
std::vector<std::vector<int>> carsOnStreets(const Network& net, const World& world)
{
	std::vector<std::vector<int>> cells(net.streets.size());
	for(size_t i = 0; i < net.streets.size(); ++i)	// One cell per drawn character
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

const int frame_every_ticks = 10;	// Draw a frame every 10 ticks = 1 simulated second
const int frame_delay_ms = 50;	// Real-time pause between frames: bigger = slower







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








// Benchmark runner. Runs every spawn rate with every seed and writes the result in a text file
void runBenchmark(const Network& net, const std::vector<double>& rates, const std::vector<int>& seeds, int totalTicks, const char* fileName)
{
	std::FILE* f = nullptr;
	fopen_s(&f, fileName, "w");
	if (!f) { std::printf("Could not open %s for writing\n", fileName); return; }

	std::fprintf(f, "Traffic simulation benchmark: %d ticks (%.0f simulated seconds) per run\n\n", totalTicks, totalTicks * tick_s);
	std::fprintf(f, "%-6s %-5s %8s %8s %13s %10s %11s %7s\n", "Rate", "Seed", "Spawned", "Arrived", "AvgTravel(s)", "Cars/hour", "Collisions", "Missed");

	for (double rate : rates)
	{
		// Sums for calculating the mean of this rate
		double sumSpawned = 0;
		double sumArrived = 0;
		double sumTravelTime = 0;
		double sumThroughput = 0;
		double sumCollisions = 0;
		double sumMissed = 0;

		// Loops through every seed
		for (int seed : seeds)
		{
			RunResult r = runSimulation(net, rate, seed, totalTicks, false);

			// Writes the results of this run
			std::fprintf(f, "%-6.1f %-5d %8d %8d %13.1f %10.1f %11d %7d\n",
				rate, seed, r.spawned, r.arrived, r.avgTravelTime,
				r.throughputPerHour, r.collisions, r.missedSpawns);

			// Adds the results to the running sums
			sumSpawned += r.spawned;
			sumArrived += r.arrived;
			sumTravelTime += r.avgTravelTime;
			sumThroughput += r.throughputPerHour;
			sumCollisions += r.collisions;
			sumMissed += r.missedSpawns;
		}	

		// Calculates and writes the mean values of this rate (once, after all the seeds)
		if (!seeds.empty())
		{
			double n = (double)seeds.size();

			std::fprintf(f, "%-6.1f %-5s %8.1f %8.1f %13.1f %10.1f %11.1f %7.1f\n\n", rate, "mean", sumSpawned / n,sumArrived / n,
				sumTravelTime / n,
				sumThroughput / n,
				sumCollisions / n,
				sumMissed / n);
		}
	}

	std::fclose(f);	// Closes the file once, after everything is written
}


//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

 // This is the checker that sees if all functional requirements pass or fail
int failures = 0;
void check(const char* name, bool ok)
{
	std::printf("[%s] %s\n", ok ? "Pass" : "Fail", name);
	if (!ok) ++failures;
}

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------




























// ADDITIONAL SETTINGS FOR THE SIMULATION (change these before building)

const bool run_tests = true;       // True: runs all the checks (set show_animation to false at the same time)
const bool run_benchmark = false;   // True: runs the benchmark and writes the results to a text file
const bool show_animation = false;   // True: shows the text animation
const bool demo_mode = true;        // True: small settings for a quick demo; false: the full settings for the thesis

const double anim_rate = 15.0;      // Spawn rate of the animation (cars per minute per node)
const int anim_ticks = 3600;        // 3600 ticks = 6 simulated minutes

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

// The Main Function
int main()
{
	// Network Setup

	Network city(12);

	// These are the 17 streets each with their connection as in Table 1.
	city.addTwoWay(1, 2, 1000, 80);
	city.addOneWay(2, 3, 1000, 50);
	city.addOneWay(3, 6, 500, 30);
	city.addOneWay(6, 9, 500, 50);
	city.addOneWay(9, 12, 500, 30);
	city.addTwoWay(12, 11, 1000, 80);
	city.addOneWay(11, 10, 1000, 50);
	city.addOneWay(10, 7, 500, 50);
	city.addOneWay(7, 4, 500, 50);
	city.addOneWay(4, 1, 500, 50);
	city.addTwoWay(2, 5, 500, 40);
	city.addTwoWay(4, 5, 1000, 30);
	city.addTwoWay(5, 6, 1000, 30);
	city.addTwoWay(5, 8, 500, 30);
	city.addTwoWay(7, 8, 1000, 30);
	city.addTwoWay(8, 9, 1000, 30);
	city.addTwoWay(8, 11, 500, 40);

	std::printf("\n");

	//----------------------------------------------------------------------------
	//----------------------------------------------------------------------------

	if (run_tests)
	{
		std::printf("\n FR1: Road Representation \n");
		// FR1 – Road Representation

		// Test to see if everything is met and in order.
		check("12 intersections", city.nodeCount == 12);
		check("26 directed edges", city.streets.size() == 26);
		check("Network is strongly connected", city.isStronglyConnected());
		check("2->3 exists (one-way)", city.hasEdge(2, 3));
		check("3->2 does not exist", !city.hasEdge(3, 2));

		// A negative test - 1->2->3 must NOT count as strongly connected
		Network chain(3);
		chain.addOneWay(1, 2, 500, 50);
		chain.addOneWay(2, 3, 500, 50);
		check("One-way chain is not strongly connected", !chain.isStronglyConnected());

		//----------------------------------------------------------------------------
		//----------------------------------------------------------------------------

		std::printf("\n FR2: Vehicle Spawn \n");
		// FR2 – Vehicle Spawn

		// Free-flow travel time checks from Table 1 in the Senior Thesis.
		check("Free-flow 1->2 = 45 s", std::lround(city.streets[city.findStreet(1, 2)].freeFlowSeconds()) == 45);
		check("Free-flow 2->3 = 72 s", std::lround(city.streets[city.findStreet(2, 3)].freeFlowSeconds()) == 72);
		check("Free-flow 3->6 = 60 s", std::lround(city.streets[city.findStreet(3, 6)].freeFlowSeconds()) == 60);
		check("Free-flow 6->9 = 36 s", std::lround(city.streets[city.findStreet(6, 9)].freeFlowSeconds()) == 36);
		check("Free-flow 5->6 = 120 s", std::lround(city.streets[city.findStreet(5, 6)].freeFlowSeconds()) == 120);

		// Test random vehicle spawn intervals.
		double total = 0;
		int shortest = 1000000;

		for (int i = 0; i < 100000; ++i)
		{
			int t = randomIntervalTicks(10.0);       // 10 cars per minute
			total += t;
			if (t < shortest) shortest = t;
		}

		double meanSeconds = total / 100000 * tick_s;
		check("Mean gap is about 6 s at 10 cars/min", meanSeconds > 5.8 && meanSeconds < 6.2);
		check("A gap is never shorter than 1 tick", shortest >= 1);

		// Test random destination selection.
		bool neverSelf = true;
		std::vector<int> picked(13, 0);

		for (int i = 0; i < 110000; ++i)
		{
			int d = randomDestination(5, city.nodeCount);
			if (d == 5 || d < 1 || d > 12) neverSelf = false;
			else ++picked[d];
		}

		bool evenlySpread = true;
		for (int n = 1; n <= 12; ++n)
		{
			if (n != 5 && (picked[n] < 9500 || picked[n] > 10500))
				evenlySpread = false;
		}

		check("Destination is never the spawn node", neverSelf);
		check("The other 11 nodes are picked about equally", evenlySpread);

		// Test whether a street has enough room for a new vehicle.
		std::vector<Vehicle> testCars;
		check("An empty street has room", streetHasRoom(testCars, 0));

		Vehicle blocker;        // Car that is already standing on street 0
		blocker.street = 0;
		blocker.active = true;
		blocker.x = 5.0;        // Put the car on the street
		testCars.push_back(blocker);

		check("A car 5 m from the start blocks the spawn", !streetHasRoom(testCars, 0));

		testCars[0].x = 6.5;    // Move the car to the minimum distance [4.5 meters car length + 2 meters safety gap]
		check("A car exactly 6.5 m away leaves room", streetHasRoom(testCars, 0));

		testCars[0].x = 1.0;
		check("A car on another street does not block", streetHasRoom(testCars, 1));    // Mustn't block street 1

		//----------------------------------------------------------------------------
		//----------------------------------------------------------------------------

		std::printf("\n FR2: Vehicle Spawn (spawn schedule) \n");
		// FR2 – Vehicle Spawn

		// One simulated hour, 10 cars per min per node.
		World hour = makeWorld(10.0);
		bool carsOk = true;

		for (int tick = 0; tick < 36000; ++tick)        // 36k ticks multiplied by 0.1 makes 1 hour
		{
			spawnStep(city, hour, tick);        // The spawn nodes create cars if the time to create a car has come

			for (const Vehicle& c : hour.cars)        // Looks at every car that was created
			{
				if (c.street < 0 || c.route.streetIdx.empty())
				{
					carsOk = false;
					continue;
				}

				int origin = city.streets[c.street].from;
				bool isSpawnNode = origin == 1 || origin == 5 || origin == 6 || origin == 12;

				if (!isSpawnNode || c.destination == origin || c.v != 0 || c.x != 0
					|| c.street != c.route.streetIdx.front()
					|| city.streets[c.route.streetIdx.back()].to != c.destination)
					carsOk = false;    // Route should end at the final destination
			}

			hour.cars.clear();    // Pretend that the cars drive away right away
		}

		bool countsOk = true;
		for (const SpawnNode& s : hour.spawners)
			if (s.spawned < 500 || s.spawned > 700)
				countsOk = false;    // 10 cars per minute times 60 minutes makes 600

		check("Each spawn node creates about 600 cars in one hour at 10 cars/min", countsOk);
		check("Every created car is valid", carsOk);
		check("No missed spawns while the streets are empty", hour.missedSpawns == 0);

		// This is for when cars never leave. The streets will fill up and the car spawns must be counted as skipped.
		World jam = makeWorld(60.0);

		for (int tick = 0; tick < 600; ++tick)
			spawnStep(city, jam, tick);    // For 1 min the cars stay where they spawned

		check("A full street makes spawns get skipped and counted", jam.missedSpawns > 0);
		check("At most one waiting car per first street", jam.cars.size() <= 8);

		//----------------------------------------------------------------------------
		//----------------------------------------------------------------------------

		std::printf("\n FR3: Route Planning \n");
		// FR3 - Route Planning 

		// Check expected routes from Table 1.
		check("Route 1->12", routeIs(city, 1, 12, { 1, 2, 5, 8, 11, 12 }, 240));
		check("Route 12->1", routeIs(city, 12, 1, { 12, 11, 10, 7, 4, 1 }, 225));
		check("Route 1->3", routeIs(city, 1, 3, { 1, 2, 3 }, 117));
		check("Route 3->1 (one-way streets force the long way)", routeIs(city, 3, 1, { 3, 6, 5, 2, 1 }, 270));
		check("Route 10->3", routeIs(city, 10, 3, { 10, 7, 4, 1, 2, 3 }, 225));

		// Check that all possible routes are valid chains of real streets.
		bool allValid = true;    // This is always true unless a route is broken

		for (int from = 1; from <= 12; ++from)
			for (int to = 1; to <= 12; ++to)
			{
				if (from == to) continue;        // A car never goes from an intersection to itself

				Route r = findRoute(city, from, to);

				if (r.streetIdx.empty()) { allValid = false; continue; }            // If no route then failure
				if (city.streets[r.streetIdx.front()].from != from) allValid = false;    // The first street should start at the spawn point
				if (city.streets[r.streetIdx.back()].to != to) allValid = false;        // Last street should end at the final destination point

				for (size_t i = 1; i < r.streetIdx.size(); i++)
					if (city.streets[r.streetIdx[i]].from != city.streets[r.streetIdx[i - 1]].to)
						allValid = false;
			}

		check("All 132 routes are valid chains of real streets", allValid);

		//----------------------------------------------------------------------------
		//----------------------------------------------------------------------------

		std::printf("\n FR4: Vehicle Movement \n");
		// FR4 - Vehicle movement
		// IDM checks
		check("IDM: a standing car on an empty road accelerates at a_max", std::fabs(idm(0, 13.9, false, 0, 0) - a_max) < 1e-9);
		check("IDM: a car at its desired speed on an empty road does not accelerate", std::fabs(idm(13.9, 13.9, false, 0, 0)) < 1e-9);
		check("IDM: a car brakes when the gap ahead is small", idm(10, 13.9, true, 5, 10) < 0);
		check("IDM: a car far behind its leader still accelerates", idm(10, 13.9, true, 1000, 10) > 0);
		check("IDM: a gap of zero does not break the formula", std::isfinite(idm(5, 13.9, true, 0, 0)));


		// The leader on the next street: car at 990 m, standing car at 10 m on the next street
		Route r13 = findRoute(city, 1, 3);
		std::vector<Vehicle> look(2);
		look[0].route = r13;
		look[0].street = r13.streetIdx[0];		// look[0] is on the first street of the route
		look[0].x = 990;	// 10 m before the end of the 1000 m street
		look[0].v = 10;
		look[1].street = r13.streetIdx[1];	// [1] is on the next street
		look[1].x = 10;		// Car positioned 10 m into the next street
		look[1].v = 0;			//  Stationary car to test if stopped cars are being detected
		double gap = 0, leaderSpeed = -1;
		bool seen = findLeader(city, look, 0, gap, leaderSpeed);

		check("A car sees a standing car on the next street (gap 15.5 m)", seen && std::fabs(gap - 15.5) < 1e-9 && leaderSpeed == 0);
		look[1].active = false;
		check("A car with nobody ahead sees no leader", !findLeader(city, look, 0, gap, leaderSpeed));

		// A car 0.1 meters before the end of its street
		World hop;
		Vehicle c;
		c.route = r13;
		c.street = r13.streetIdx[0];
		c.x = 999.9;	// 0.1 m before the end, so one tick is enough to cross it
		c.v = 10;	// 10 m/s means the car moves about 1 m in one tick (0.1 s), so it crosses the end by about 0.9 m
		c.v0 = 80 / 3.6;	// 80 km/h is the speed limit of the first street (1 towards 2), converted to m/s
		hop.cars.push_back(c);
		moveStep(city, hop);	// One tick

		check("At the end of a street a car continues on the next street of its route", hop.cars.size() == 1 && hop.cars[0].street == r13.streetIdx[1] && hop.cars[0].routeStep == 1);
		check("It keeps the leftover distance", hop.cars[0].x > 0 && hop.cars[0].x < 5);
		check("Its desired speed becomes the speed limit of the new street", std::fabs(hop.cars[0].v0 - 50 / 3.6) < 1e-9);

		// One way street test, a fast car approaches a slow one.
		Network line(2);
		line.addOneWay(1, 2, 1000, 50);
		World w;
		Vehicle slow, fast;
		slow.id = 1; slow.route.streetIdx = { 0 }; slow.street = 0; slow.x = 100; slow.v = 30 / 3.6; slow.v0 = 30 / 3.6;
		fast.id = 2; fast.route.streetIdx = { 0 }; fast.street = 0; fast.x = 0;   fast.v = 50 / 3.6; fast.v0 = 50 / 3.6;
		w.cars = { slow, fast };		// cars[0] is the slow car, cars[1] is the fast car
		double smallestGap = 1e9;
		for (int tick = 0; tick < 800; ++tick)	// 80 seconds: long enough for the fast car to catch up and settle, and the slow car (about 770 m by then) is still on the street
		{
			moveStep(line, w);
			double g = w.cars[0].x - w.cars[1].x - car_length;	// Bumper - to - bumper gap between the two cars
			if (g < smallestGap) smallestGap = g;	// Remember the closest distance they've ever got
		}
		double finalGap = w.cars[0].x - w.cars[1].x - car_length;

		check("A fast car behind a slow car never gets closer than the minimum gap", smallestGap > min_gap);
		check("The fast car ends up at the speed of the slow car", std::fabs(w.cars[1].v - w.cars[0].v) < 0.3);
		check("The gap between them ends up safe and stable", finalGap > 5 && finalGap < 40);

		// A single car drives its whole route and then disappears
		World trip;
		Route r = findRoute(city, 1, 12);
		Vehicle lone;
		lone.id = 1;
		lone.route = r;
		lone.street = r.streetIdx.front();
		lone.v0 = city.streets[lone.street].limit_kmh / 3.6;
		trip.cars.push_back(lone);
		int ticks = 0;

		while (!trip.cars.empty() && ticks < 20000) { moveStep(city, trip); ++ticks; }
		double seconds = ticks * tick_s;

		check("A lone car drives its whole route and disappears at its destination", trip.cars.empty() && trip.arrived == 1);
		check("The trip takes at least the free-flow time, but less than twice as long", seconds >= r.cost_s && seconds < 2 * r.cost_s);

		//----------------------------------------------------------------------------
		//----------------------------------------------------------------------------

		std::printf("\n FR5: Time Steps \n");
		// FR5 - Time Steps

		// Check to see if two runs are identical
		auto same = [](const RunResult& x, const RunResult& y)
			{
				if (x.spawned != y.spawned || x.arrived != y.arrived || x.missedSpawns != y.missedSpawns || x.carsOnRoad != y.carsOnRoad
					|| x.collisions != y.collisions || x.carsRemoved != y.carsRemoved || x.avgTravelTime != y.avgTravelTime) return false;

				for (size_t i = 0; i < x.collisionLog.size(); ++i)	// The same size because the collision counts are equal
				{
					const Collision& p = x.collisionLog[i];
					const Collision& q = y.collisionLog[i];

					if (p.timeSeconds != q.timeSeconds || p.carA != q.carA || p.carB != q.carB || p.street != q.street) return false;
				}

				return true;	// Nothing differed, so the two runs are identical
			};

		RunResult shortRun = runSimulation(city, 10.0, 7, 6000, false);		// 6000 ticks are equal to 600 seconds in the simulation
		check("Simulated time equals ticks x 0.1 s", shortRun.ticksRun == 6000 && std::fabs(shortRun.simulatedSeconds - 600.0) < 1e-9);

		RunResult b1 = runSimulation(city, 10.0, 7, 12000, false);	// 20 simulated minutes
		RunResult b2 = runSimulation(city, 10.0, 7, 12000, false);	// The same settings and seed again

		check("Two runs with the same seed give identical results", same(b1, b2));

		RunResult otherSeed = runSimulation(city, 10.0, 8, 12000, false);		// Another seed
		check("A different seed gives different results", !same(b1, otherSeed));


		check("Cars do arrive at their destinations", b1.arrived > 0);


		RunResult heavy = runSimulation(city, 15.0, 7, 6000, false);	// 15 cars per minute per node
		check("A heavy load (15 cars/min per node) causes missed spawns", heavy.missedSpawns > 0);


		World sample;
		Vehicle v1, v2, v3;
		v1.street = 0; v2.street = 0; v3.street = 5;
		sample.cars = { v1, v2, v3 };
		std::vector<int> counts = carsPerStreet(city, sample);

		check("Cars per street: two cars on street 0, one on street 5", counts[0] == 2 && counts[5] == 1 && counts[1] == 0);

		std::vector<int> laneCells(link_len, 0);	// An empty lane: no cars in any cell
		laneCells[5] = 1;	// One car in cell 5
		laneCells[8] = 3;	// Three cars in cell 8
		std::string drawn = lane(true, true, laneCells);
		check("A lane shows 'o' for one car and a digit for several cars", drawn[5] == 'o' && drawn[8] == '3');

		World sample2;
		Vehicle a, b, c2, d, e;
		a.street = city.findStreet(1, 2);  a.x = 10;	// right-going street
		b.street = city.findStreet(2, 1);  b.x = 10;	// left-going street
		c2.street = city.findStreet(2, 5); c2.x = 10;	// down street
		d.street = city.findStreet(5, 2);  d.x = 10;	// up street
		e.street = city.findStreet(1, 2);  e.x = 15;	// shares the first cell with 'a'
		sample2.cars = { a, b, c2, d, e };
		auto cells = carsOnStreets(city, sample2);
		check("Start of a right-going street is its first cell (two cars share it)", cells[city.findStreet(1, 2)][0] == 2);
		check("Start of a left-going street is its LAST cell", cells[city.findStreet(2, 1)][link_len - 1] == 1);
		check("Start of a down street is its first line", cells[city.findStreet(2, 5)][0] == 1);
		check("Start of an up street is its LAST line", cells[city.findStreet(5, 2)][link_rows - 1] == 1);


		// Crashed cars now leave the road
		check("No cars are lost: spawned = arrived + still on the road + removed after crashes", b1.spawned == b1.arrived + b1.carsOnRoad + b1.carsRemoved);

		RunResult h1 = runSimulation(city, 15.0, 3, 12000, false);
		RunResult h2 = runSimulation(city, 15.0, 3, 12000, false);
		check("Two heavy runs with the same seed have identical collision logs", h1.collisions > 0 && same(h1, h2));

		//----------------------------------------------------------------------------
		//----------------------------------------------------------------------------

		std::printf("\n FR6: Collisions \n");

		// FR6 - Collision detection
		Network line2(2);
		line2.addOneWay(1, 2, 1000, 50);


		// Two cars that are overlapped. The car behind is 3 meters behind, making the gap -1.5

		World crash;
		Vehicle front, back;
		front.id = 1; front.route.streetIdx = { 0 }; front.street = 0; front.x = 100; front.v0 = 50 / 3.6;
		back.id = 2;  back.route.streetIdx = { 0 }; back.street = 0; back.x = 97;  back.v0 = 50 / 3.6;
		crash.cars = { front, back };

		collisionStep(line2, crash, 100);	// 100 ticks are equal to 10 seconds
		check("Overlapping cars are counted as one collision", crash.collisions.size() == 1);
		check("The collision is logged with time, both car IDs and the street",
			crash.collisions.size() == 1 && std::fabs(crash.collisions[0].timeSeconds - 10.0) < 1e-9
			&& std::min(crash.collisions[0].carA, crash.collisions[0].carB) == 1
			&& std::max(crash.collisions[0].carA, crash.collisions[0].carB) == 2
			&& crash.collisions[0].street == 0);


		collisionStep(line2, crash, 101);	// The cars are still overlapped after 1 tick 
		check("The same pair is not counted again while the cars overlap", crash.collisions.size() == 1);


		// Cars are 1 meter apart: closer than the 2 m minimum gap, but not touching
		World close;
		back.x = 94.5;	// gap = 100 - 94.5 - 4.5 = 1 m
		close.cars = { front, back };
		collisionStep(line2, close, 1);
		check("Cars closer than the 2 m minimum gap but not touching are not a collision", close.collisions.empty());
		back.x = 97;


		// The crashed cars stay still for 5 seconds. Then they are removed
		bool stayedStill = true;
		int tick = 101;

		while (!crash.cars.empty() && tick < 400)
		{
			++tick;
			moveStep(line2, crash);
			collisionStep(line2, crash, tick);

			for (const Vehicle& v : crash.cars)
			{
				if (v.v != 0 || (v.id == 1 && v.x != 100) || (v.id == 2 && v.x != 97)) stayedStill = false;
			}
		}

		check("Crashed cars stay where they are", stayedStill);
		check("Crashed cars are removed 5 s after the crash", crash.cars.empty() && tick == 150);
		check("Removed crashed cars are not counted as arrived", crash.arrived == 0 && crash.removedByCrash == 2);


		// Cars overlap across an intersection. 1 meter before the end of one street and 1 meter into the next street
		Network two(3);
		two.addOneWay(1, 2, 1000, 50);
		two.addOneWay(2, 3, 1000, 50);
		World across;
		Vehicle behind, ahead;
		behind.id = 1; behind.route.streetIdx = { 0, 1 }; behind.street = 0; behind.x = 999;
		ahead.id = 2; ahead.route.streetIdx = { 1 }; ahead.street = 1; ahead.x = 1;
		across.cars = { behind, ahead };

		collisionStep(two, across, 1);
		check("Cars overlapping across an intersection are detected", across.collisions.size() == 1);


		// Distracted driver ignores a car ahead
		World distracted, careful;
		Vehicle slow2, fast2;
		slow2.id = 1; slow2.route.streetIdx = { 0 }; slow2.street = 0; slow2.x = 100; slow2.v = 30 / 3.6; slow2.v0 = 30 / 3.6;
		fast2.id = 2; fast2.route.streetIdx = { 0 }; fast2.street = 0; fast2.x = 0;   fast2.v = 50 / 3.6; fast2.v0 = 50 / 3.6;
		careful.cars = { slow2, fast2 };
		fast2.ignoresLeader = true;
		distracted.cars = { slow2, fast2 };	// The fast car ignores the slow one

		for (int t = 0; t < 800; ++t)	// 80 seconds
		{
			moveStep(line2, distracted);
			collisionStep(line2, distracted, t);
			moveStep(line2, careful);
			collisionStep(line2, careful, t);
		}

		check("A distracted driver who ignores the car ahead causes exactly one collision", distracted.collisions.size() == 1);
		check("The same two cars with a normal driver never collide", careful.collisions.empty());


		//----------------------------------------------------------------------------
		//----------------------------------------------------------------------------


		// FR7 - Benchmark measurements
		std::printf("\n FR7: Benchmark Measures \n");

		// One car is alone on a 1 km street going at 50 km/h. Free-flow time is 72 seconds

		Network street(2);
		street.addOneWay(1, 2, 1000, 50);
		World solo;
		Vehicle car;
		car.id = 1; car.route.streetIdx = { 0 }; car.street = 0;
		car.v0 = 50 / 3.6;
		car.spawnTick = 0;
		solo.cars.push_back(car);

		for (int tick = 0; tick < 2000 && !solo.cars.empty(); ++tick)
		{
			solo.currentTick = tick;
			moveStep(street, solo);
		}

		double soloTime = solo.arrived == 1 ? solo.travelTimeSum / solo.arrived : -1;
		check("A lone car on an empty street needs about the free-flow time (72 s up to 1.3x)", soloTime >= 72.0 && soloTime < 1.3 * 72.0);



		// One simulated hour - throughput in cars per hour is equal to the number of the cars that have arrived
		RunResult hourRun = runSimulation(city, 2.0, 1, 36000, false);
		check("Throughput of a one-hour run equals the number of arrived cars", std::fabs(hourRun.throughputPerHour - hourRun.arrived) < 1e-9);
		check("Average travel time is at least the shortest free-flow time (36 s)", hourRun.avgTravelTime >= 36.0);


		// Light load on the network against a heavy load
		RunResult light = runSimulation(city, 1.0, 1, 12000, false);
		RunResult heavyRun = runSimulation(city, 15.0, 1, 12000, false);
		check("A heavy load causes more collisions than a light load", heavyRun.collisions > light.collisions);
		check("A heavy load causes more spawns to be missed than a light load", heavyRun.missedSpawns > light.missedSpawns);
		check("A heavy load causes trips to take longer compared to a light load", heavyRun.avgTravelTime > light.avgTravelTime);



		// Results file
		runBenchmark(city, { 1.0, 5.0 }, { 1, 2 }, 6000, "test_results.txt");

		std::FILE* f = nullptr;
		fopen_s(&f, "test_results.txt", "r");

		char firstLine[200] = "";
		bool fileOk = f != nullptr && std::fgets(firstLine, sizeof(firstLine), f) != nullptr &&
			std::string(firstLine).find("benchmark") != std::string::npos;

		if (f) std::fclose(f);
		check("The results are written in a file", fileOk);

		//----------------------------------------------------------------------------
		//----------------------------------------------------------------------------

		// NFR1 test
		std::printf("\n NFR1: Overall performance \n");

		for (int rep = 1; rep <= 3; ++rep)
		{
			auto start = std::chrono::steady_clock::now();
			RunResult timed = runSimulation(city, 15.0, rep, 36000, false);
			double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
			std::printf("   run %d: %.2f s for %.0f simulated s (%.0fx real time)\n", rep, seconds, timed.simulatedSeconds, timed.simulatedSeconds / seconds);
			check("One simulated hour at 15 cars/min takes less than 36 s", seconds < 36.0);
		}


		//----------------------------------------------------------------------------
		//----------------------------------------------------------------------------

		std::printf("\n Wrong or missing data \n");

		Network small(3);
		small.addOneWay(0, 1, 500, 50);		// Intersection 0 is non existent
		small.addOneWay(1, 4, 500, 50);		// Intersection 4 is non existent


		check("Streets with non-existing intersections are ignored", small.streets.empty());
		check("A route with a non-existing intersection is empty", findRoute(city, 0, 5).streetIdx.empty() && findRoute(city, 1, 13).streetIdx.empty());
		check("A route to an unreachable intersection is empty", findRoute(chain, 3, 1).streetIdx.empty());	// Chain 1 -> 2 -> 3 has no way back
		check("A route from an intersection to itself is empty", findRoute(city, 5, 5).streetIdx.empty());


		RunResult none = runSimulation(city, 0.0, 1, 6000, false);		// Spawn rate of 0
		check("A spawn rate of zero creates no cars and does not crash", none.spawned == 0 && none.arrived == 0 && none.collisions == 0);

		RunResult zeroTicks = runSimulation(city, 5.0, 1, 0, false);	// Run of 0 ticks
		check("A run of zero ticks gives empty results without dividing by zero", zeroTicks.spawned == 0 && zeroTicks.avgTravelTime == 0.0 && zeroTicks.throughputPerHour == 0.0);

		std::printf("\nTests finished. Failures: %d\n", failures);
	}


	//----------------------------------------------------------------------------
	//----------------------------------------------------------------------------

	if (run_benchmark)
	{
		std::vector<double> rates = { 1.0, 2.0, 5.0, 10.0, 15.0, 20.0 };	// The full settings
		std::vector<int> seeds = { 1, 2, 3, 4, 5 };

		int ticks = 36000;		// One simulated hour per run
		const char* fileName = "benchmark_results.txt";


		if (demo_mode)		// Settings for the actual demo
		{
			rates = { 1.0, 5.0, 10.0 };
			seeds = { 1, 2 };
			ticks = 6000;	// Ten simulated minutes per run
			fileName = "demo_results.txt";	// Not the same file as the thesis results
		}

		std::printf("Running the benchmark, please wait...\n");
		runBenchmark(city, rates, seeds, ticks, fileName);
		std::printf("Finished. Results can be found in %s\n", fileName);
	}

	if (show_animation)
	{
		city.printMap();	// Displays the empty network
		std::printf("\nPress Enter to start the simulation...");
		(void)std::getchar();	
		watchSimulation(city, anim_rate, 1, anim_ticks);
	}

	return failures;
}