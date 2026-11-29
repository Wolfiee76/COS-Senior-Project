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
#include <filesystem>


// This is for the size of the streets once the program runs and 
const int link_len = 24;   // Length of a horizontal street using characters.
const int link_rows = 6;   // Length of a vertical street, uses lines as length.
const char road_char = '.';   // What the road uses to be drawn.


struct Street // Only one directed edge of the graph
{
	int from, to;		// The numbers of the intersections.
	double length_m;	// 500m or 1km depending which road
	double limit_kmh;	// The speed limit of the streets
	double freeFlowSeconds() const { return length_m / (limit_kmh / 3.6); }
};

// Streets between neighbours in the same row are drawn horizontally, the others vertically
bool isHorizontalStreet(const Street& s) { return std::abs(s.from - s.to) == 1; }

/// One character for a cell of the road: 'o' = one car, a digit = several cars, '+' = 10 or more
char carChar(int n) { return n == 1 ? 'o' : (n > 9 ? '+' : (char)('0' + n)); }

// One lane of a horizontal street; 'cars' holds the number of cars in each cell of the lane
std::string lane(bool exists, bool goesRight, const std::vector<int>& cars)
{
	if (!exists) return std::string(link_len, ' ');
	std::string s(link_len, road_char);

	if (goesRight) s.back() = '>';
	else s.front() = '<';

	for (size_t i = 0; i < cars.size() && i < s.size(); ++i)	// Draw the cars over the dots
		if (cars[i] > 0) s[i] = carChar(cars[i]);
	return s;
}


struct Network
{
	int nodeCount;
	std::vector<Street> streets;                // This is for every directed edge of the graph.
	std::vector<std::vector<int>> outgoing;     // Outgoing[u] = indexes (into streets) of the streets leaving u.

	explicit Network(int n) : nodeCount(n), outgoing(n + 1) {}   // n + 1 allows us to use numbers from 1 to 12 and ignore 0.

	// One-way street = one directed edge
	void addOneWay(int a, int b, double length_m, double limit_kmh)
	{
		if (a <1 || a > nodeCount || b < 1 || b > nodeCount) return;	// Ignores the streets  that use intersections which are non existant

		streets.push_back({ a, b, length_m, limit_kmh });    // This stores the street.
		outgoing[a].push_back((int)streets.size() - 1);    // This remembers the indesx for intersection a.
	}

	// Two way street = two directed edges
	void addTwoWay(int a, int b, double length_m, double limit_kmh)
	{
		addOneWay(a, b, length_m, limit_kmh);	// a goes to b
		addOneWay(b, a, length_m, limit_kmh);	// b goes to a
	}

	// How many intersections can be reached beginning form the spawn node
	int reachableFrom(int start) const
	{
		std::vector<bool> seen(nodeCount + 1, false);   // "seen[n]" becomes true once intersection n has been found
		std::vector<int> toVisit;                       // Intersections that need to be looked at.
		toVisit.push_back(start);
		seen[start] = true;
		int count = 0;

		while (!toVisit.empty())
		{
			int u = toVisit.back();      // Takes one intersection from the list
			toVisit.pop_back();
			++count;                     // It's reachable, so count it

			for (int idx : outgoing[u])		//Looks at every street before leaving it
			{
				int next = streets[idx].to;		// Where the street leads to?
				if (!seen[next])                
				{
					seen[next] = true;
					toVisit.push_back(next);
				}
			}
		}

		return count;
	}

	 // Are the streets strongly connected - every intersection can be rerached from every other one.
	bool isStronglyConnected() const
	{
		for (int n = 1; n <= nodeCount; n++)	// Tries every intersecion as a start point
			if (reachableFrom(n) != nodeCount) return false;	// One of them can't reach everything, so no.
		return true;
	}


	// A street that goes from a to be?
	bool hasEdge(int a, int b) const
	{
		return findStreet(a, b) != -1;
	}


	int findStreet(int a, int b) const
	{
		for (int idx : outgoing[a])
			if (streets[idx].to == b) return idx;
		return -1;
	}


	void printMap(const std::vector<std::vector<int>>& cells = std::vector<std::vector<int>>(), int cols = 3) const
	{
		// The cars in every cell of the street a->b (empty if there is no street or no data)
		auto cellsOn = [&](int a, int b) -> const std::vector<int>&
			{
				static const std::vector<int> none;
				int idx = findStreet(a, b);
				return (idx == -1 || cells.empty()) ? none : cells[idx];
			};

		int rows = nodeCount / cols;
		for (int r = 0; r < rows; ++r)
		{
			// One row of intersections. The lane going RIGHT is drawn next to them
			for (int c = 0; c < cols; ++c)
			{
				int n = r * cols + c + 1;
				std::printf("[%2d]", n);
				if (c < cols - 1)
					std::printf("%s", lane(hasEdge(n, n + 1), true, cellsOn(n, n + 1)).c_str());
			}
			std::printf("\n");

			// The lane going LEFT, one line below
			for (int c = 0; c < cols; ++c)
			{
				int n = r * cols + c + 1;
				std::printf("    ");
				if (c < cols - 1)
					std::printf("%s", lane(hasEdge(n + 1, n), false, cellsOn(n + 1, n)).c_str());
			}
			std::printf("\n");

			if (r < rows - 1)	// Vertical streets
			{
				for (int line = 0; line < link_rows; ++line)
				{
					for (int c = 0; c < cols; ++c)
					{
						int n = r * cols + c + 1;
						bool down = hasEdge(n, n + cols);
						bool up = hasEdge(n + cols, n);
						const std::vector<int>& downCells = cellsOn(n, n + cols);
						const std::vector<int>& upCells = cellsOn(n + cols, n);
						char d = !down ? ' ' : (line == link_rows - 1 ? 'v' : road_char);
						char u = !up ? ' ' : (line == 0 ? '^' : road_char);

						// Draw the cars over the dots of this line
						if (down && line < (int)downCells.size() && downCells[line] > 0) d = carChar(downCells[line]);
						if (up && line < (int)upCells.size() && upCells[line] > 0) u = carChar(upCells[line]);

						std::printf("%c  %c", d, u);
						if (c < cols - 1) std::printf("%*s", link_len, "");
					}
					std::printf("\n");
				}
			}
		}
	}
	
};





// Route planning FR3
struct Route
{
	std::vector<int> streetIdx;
		double cost_s = 0;	// Overall free flow time of the route set in seconds.
};


Route findRoute(const Network& net, int origin, int destination)
{
	if (origin < 1 || origin > net.nodeCount || destination < 1 || destination > net.nodeCount) return Route{};	// Empty route = no route

	std::vector<double> cost(net.nodeCount + 1, 1e18);        // Cheapest known cost in order to reach each node.
	std::vector<int> previousStreet(net.nodeCount + 1, -1);   // The street that is used to reacch each node.
	std::vector<bool> done(net.nodeCount + 1, false);         // The finalized node.
	cost[origin] = 0;

	while (true)
	{
		int u = -1;		// The node that was chosen this round. Its negatvie beccause none are found yet
		double lowestCost = 1e18;		// Lowest cost found so far
		for (int n = 1; n <= net.nodeCount; n++)	// Looks at every interseccton
		{
			if (!done[n] && cost[n] < lowestCost)
			{
				lowestCost = cost[n];
				u = n;	// New best ccandidate
			}
		}


		if (u == -1) break;		// Nothing reachable is left, meaning the search is finished
		done[u] = true;			// The cost is final and there's no cheaper way to exists in order to reacch it
		if (u == destination) break;	// The destination has the cheapest cost, meaning we can stop early

		for (int idx : net.outgoing[u])		// Looks at every street that is leaving u
		{
			int next = net.streets[idx].to;
			double newCost = cost[u] + net.streets[idx].freeFlowSeconds();

			if (newCost < cost[next])	// We might have new cheaper cost
			{
				cost[next] = newCost;		// Remember the new ccost
				previousStreet[next] = idx;
			}
		}
	}

		Route r;

		if (cost[destination] >= 1e18)
		{
			return r;		// Desintation never reached; empty route
		}

		int node = destination;

		while (node != origin)
		{
			int street = previousStreet[node];
			r.streetIdx.push_back(street);
			node = net.streets[street].from;
		}

		std::reverse(r.streetIdx.begin(), r.streetIdx.end());
		r.cost_s = cost[destination];
		return r;
}


bool routeIs(const Network& net, int from, int to, const std::vector<int>& expectedNodes, long expectedSeconds)
{
	Route r = findRoute(net, from, to);
	std::vector<int> nodes = { from };                        // The intersections that the route passes, starting at the origin
	for (int idx : r.streetIdx) nodes.push_back(net.streets[idx].to);   // Each street adds the intersection which it leads to
	return nodes == expectedNodes && std::lround(r.cost_s) == expectedSeconds;
}


const double tick_s = 0.1;     // One tick is equal to 0.1 seconds
std::mt19937 rng(42);          // Random generator; fixed seed gives the same results every run, which helps benchmarking

// This is how many ticccks passed before the next car appears.
int randomIntervalTicks(double ratePerMinute)
{

	if (ratePerMinute <= 0) return 1000000000;

	std::exponential_distribution<double> gap(ratePerMinute / 60.0);	// This is because the distibution needs to have the rate per second.
	int ticks = (int)std::lround(gap(rng) / tick_s);	// This is raandom gap converted into seconds.. The ticks are rounded to the nearest tick
	return ticks < 1 ? 1 : ticks;		// It's never less than 1 ticck
}

// Random final destination that is not a spawn node.
int randomDestination(int spawnNode, int nodeCount)
{
	std::uniform_int_distribution<int> pick(1, nodeCount - 1);	// One number less than the max amt of nodes
	int d = pick(rng);			// Picks random node from the 12
	return d >= spawnNode ? d + 1 : d;
}

struct SpawnNode
{
	int node;		// The intersections - 1, 5, 6, or 12
	int nextSpawnTick;		// This is for when the next car is due
	int spawned = 0;	// How many cars got created by the node
};


const double car_length = 4.5;	// The car length in meters
const double min_gap = 2.0;	// The safe gap between 2 cars
const double a_max = 1.5;        // The max acceleration (m/s^2)
const double b_comf = 2.0;       // The comfortable braking (m/s^2)
const double t_headway = 1.5;    // Desired time headway (s)
const double gap_floor = 0.1;    // The smallest gap the formula uses (m). It prevents division by zero

struct Vehicle
{
	int id = 0;
	int spawnTick = 0;
	int destination = 0;
	Route route;	// The streets that the car needs to drive.
	int routeStep = 0;	// The street that the car is on. 0 for the first one.
	int street = -1;
	double x = 0;            // The position of the car along that street in meters (0 = the start of the street)
	double v = 0;            // The speed set in meters per second m/s
	double v0 = 0;           // The Desired speed in m/s; the street speed limiit of the current street
	bool active = true;

	bool crashed = false;		// Becomes true after a collision: the car is stationary until it is removed
	int crashTicksLeft = 0;		// Ticks until the car is removed
	bool ignoresLeader = false;		// Distracted driver who ignores the car ahead
};

struct Collision
{
	double timeSeconds;   // when it happened
	int carA, carB;       // the IDs of the two cars
	int street;           // the street of the car behind
};

const int crash_ticks = 50;	// Crashed cars stay staationary for 5 seconds



struct World
{
	std::vector<Vehicle> cars;
	std::vector<SpawnNode> spawners;
	double ratePerMinute = 10.0;	// The spawn rate will be the same for all spawn nodes
	int nextId = 1;
	int missedSpawns = 0;	// If spawns are missed they will be counted
	int arrived = 0;		// How many cars have reached their destination

	std::vector<Collision> collisions;             // This is the log of all collisions 
	std::set<std::pair<int, int>> countedPairs;    // Pairs of car IDs that were already counted
	int removedByCrash = 0;                        // Removes the cars after collision

	int currentTick = 0;	// The tick that is simulated now
	double travelTimeSum = 0;	// The sum of arrival time minus spawn time of all cars that arrived translated in seconds

};

// This creates the fixed 4 spawned nodes, each has its own first random spawn time.
World makeWorld(double ratePerMinute)
{
	World w;
	w.ratePerMinute = ratePerMinute;
	for (int node : {1, 5, 6, 12})
		w.spawners.push_back({ node, randomIntervalTicks(ratePerMinute), 0 });
	return w;
}

// Is there room at the start of the street for a new car?
bool streetHasRoom(const std::vector<Vehicle>& cars, int streetIdx)
{
	for (const Vehicle& c : cars)
	{
		if (!c.active || c.street != streetIdx) continue;		// Ignmores ccars that left or on another street
		

		if (c.x < car_length + min_gap)		// The car is ccloser than the 6.5m gap
			return false;	// There is no free space / room for a new car.
	}
	
	
	return true;	// No cars were too close to eacch other, means there is room
}


void spawnStep(const Network& net, World& world, int tick)
{
	for (SpawnNode& s : world.spawners)
	{
		if (tick < s.nextSpawnTick) continue;    // The turn for this node hasn't come yet

		int dest = randomDestination(s.node, net.nodeCount);
		Route route = findRoute(net, s.node, dest);

		// Check whether the route exists and whether the first street has room.
		if (!route.streetIdx.empty() &&
			streetHasRoom(world.cars, route.streetIdx.front()))
		{
			Vehicle v;	// Creates the car

			
			v.id = world.nextId++;	// The unique ID
			v.spawnTick = tick;	// To note when the car was created
			v.destination = dest;
			v.route = route;
			v.routeStep = 0;		// Starts on the first street of its route (Spawn Point)
			v.street = route.streetIdx.front();
			v.x = 0;	// This is at the start of the street
			v.v = 0;	// Ccar standing still
			v.v0 = net.streets[v.street].limit_kmh / 3.6;
			v.active = true;

			world.cars.push_back(v);
			++s.spawned;
		}

		else
		{
			++world.missedSpawns;		// There is no room for the car, so spawn is skippepd.
		}

		// Draws the time of the next spawn.
		s.nextSpawnTick = tick + randomIntervalTicks(world.ratePerMinute);
	}
}

	// FR4 Vehicle movement
double idm(double v, double v0, bool hasLeader, double gap, double leaderV)
{
	double freeTerm = 1.0 - std::pow(v / v0, 4);

	// No car ahead: accelerate towards desired speed.
	if (!hasLeader)
		return a_max * freeTerm;

	// Prevent division by zero or an extremely small gap.
	gap = std::max(gap, gap_floor);

	double dv = v - leaderV;

	double sStar = min_gap + v * t_headway + (v * dv) / (2.0 * std::sqrt(a_max * b_comf));

	return a_max * (freeTerm - std::pow(sStar / gap, 2));
}



bool findLeader(const Network& net, const std::vector<Vehicle>& cars, int me, double& gap, double& leaderSpeed, int* leaderIndex = nullptr)
{
	const Vehicle& m = cars[me];	// Gets the car we are currently checking.

	int best = -1; // Stores the index of the closest car ahead.

	for (int i = 0; i < (int)cars.size(); ++i)		// Looks through all cars to find one ahead on the same street.
	{
		if (i == me) continue; // Skip the car itself.

		const Vehicle& c = cars[i];

		if (!c.active || c.street != m.street)	// Ignore cars that are inactive or on a different street.
			continue;

		if (c.x > m.x)		// Check if this car is ahead of our car.
		{
			if (best == -1 || c.x < cars[best].x)		// Keep the car if it is the first one found or closer than the previous one.
				best = i;
		}
	}

	// A leader was found on the same street.
	if (best != -1)
	{
		gap = cars[best].x - m.x - car_length;		// Calculate the distance between the two cars (bumper to bumper).

		leaderSpeed = cars[best].v;		// Get the speed of the car ahead.

		if (leaderIndex) *leaderIndex = best;	// Tells the caller which car it is.

		return true; // A leader was found.
	}

	// Check if there is another street after the current one in the route.
	// If not, there cannot be a leader on the next street.
	if (m.routeStep + 1 >= (int)m.route.streetIdx.size())
		return false;

	int nextStreet = m.route.streetIdx[m.routeStep + 1];	// Get the ID of the next street in the car's route.

	best = -1; // Reset the closest car index.

	for (int i = 0; i < (int)cars.size(); ++i)	// Look for cars on the next street.
	{
		const Vehicle& c = cars[i];

		if (!c.active || c.street != nextStreet)	// Ignore inactive cars and cars that are not on the next street.
			continue;

		if (best == -1 || c.x < cars[best].x)	// Ignore inactive cars and cars that are not on the next street.
			best = i;
	}

	// A leader was found on the next street.
	if (best != -1)
	{
		double streetLength = net.streets[m.street].length_m;		// Get the length of the street our car is currently on.
		gap = (streetLength - m.x) + cars[best].x - car_length;		// Calculate the distance to the car on the next street.
		leaderSpeed = cars[best].v;									// Get the speed of the car ahead.

		if (leaderIndex) *leaderIndex = best;	// Tell the caller which car it is

		return true; // A leader was found.
	}

	// No leader was found on either street.
	return false;
}


void moveStep(const Network& net, World& world)
{
	std::vector<double> acc(world.cars.size(), 0.0);		// Store the acceleration of each car for this simulation step.

	

	// First, calculate acceleration for every active car.
	// Nobody moves during this loop, so all cars use the same initial state.
	for (int i = 0; i < (int)world.cars.size(); ++i)
	{
		Vehicle& c = world.cars[i];

		if (!c.active) continue;

		double gap = 0.0;
		double leaderSpeed = 0.0;

		bool hasLeader = !c.ignoresLeader && findLeader(net, world.cars, i, gap, leaderSpeed);

		// Calculate the acceleration using the IDM car-following model.
		acc[i] = idm(c.v, c.v0, hasLeader, gap, leaderSpeed);
	}

	for (int i = 0; i < (int)world.cars.size(); ++i)
	{
		Vehicle& c = world.cars[i];

		if (!c.active) continue;

		// This is to ensure that a crashed car doesn't move
		if (c.crashed)
		{
			c.v = 0.0;
			continue;
		}

		// Update speed based on the calculated acceleration.
		// The maximum function prevents the car from moving backwards.
		c.v = std::max(0.0, c.v + acc[i] * tick_s);

		c.x += c.v * tick_s;		// Move the car forward using its updated speed.
		
		double streetLength = net.streets[c.street].length_m;	// Check the length of the street the car is currently travelling on.

		if (c.x >= streetLength)
		{
			// The car has reached the end of its current street.
			if (c.routeStep + 1 >= (int)c.route.streetIdx.size())		// Check whether this was the last street in its route.
			{
				c.active = false;	// The car has completed its route and is marked as inactive.
				++world.arrived;

				world.travelTimeSum += (world.currentTick - c.spawnTick) * tick_s;
			}

			else
			{
				// Move onto the next street in the car's route.
				// Subtract the previous street length to preserve the remaining distance.
				c.x -= streetLength;
				++c.routeStep;		// Advance to the next street in the route.
				c.street = c.route.streetIdx[c.routeStep];
				c.v0 = net.streets[c.street].limit_kmh / 3.6;		// Set the desired speed according to the new street's speed limit.
			}
		}
	}

	// Remove all inactive cars (those that have completed their routes).
	// erase-remove is used to clean up the vector in one operation.
	world.cars.erase(std::remove_if(world.cars.begin(),world.cars.end(), [](const Vehicle& c) { return !c.active; }),
		world.cars.end());
}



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

// Crashed car stops and stays stationary until the timer runs out
void crashCar(Vehicle& c)
{
	if (c.crashed) return;		// Car already crashed, keeps the timer running
	c.crashed = true;
	c. crashTicksLeft = crash_ticks;
	c. v = 0;
}


void collisionStep(const Network& net, World& world, int tick)
{
	for (int i = 0; i < (int)world.cars.size(); ++i)		// Counts the crashed cars
	{
		Vehicle& c = world.cars[i];

		if (!c.active || !c.crashed) continue;

		--c.crashTicksLeft;

		if (c.crashTicksLeft <= 0)
		{
			c.active = false;
			++world.removedByCrash;
		}
	}

	// Detects new collisions
	for (int i = 0; i < (int)world.cars.size(); ++i)
	{
		Vehicle& c = world.cars[i];

		if (!c.active) continue;

		double gap;
		double leaderSpeed;
		int lead = -1;

		// Finds the leader of the current car
		if (!findLeader(net, world.cars, i, gap, leaderSpeed, &lead)) continue;

		if (lead < 0) continue;	// Safety: no leader index means nothing to compare

		// No collision if a positive gap exists
		if (gap > 0) continue;

		// Get the leader car
		Vehicle& leader = world.cars[lead];
		
		// Builds a pair key while using small and large car ID's
		std::pair<int, int> key(std::min(c.id, leader.id), std::max(c.id, leader.id));

		// Checks whether a collision pair was already counted
		if (world.countedPairs.count(key)) continue;

		// Remember that a pair was counted
		world.countedPairs.insert(key);


		// This part here records the collision
		world.collisions.push_back({ tick * tick_s, c.id, leader.id, c.street });


		// Crashes both cars
		crashCar(c);
		crashCar(leader);
	}

		// Removes the cars that are no longer active
	world.cars.erase(std::remove_if(world.cars.begin(), world.cars.end(),[](const Vehicle& c) { return !c.active; }), world.cars.end());
}


// One tick of the simulation
void simulateTick(const Network& net, World& world, int tick)
{
	spawnStep(net, world, tick);
	moveStep(net, world);
	collisionStep(net, world, tick);

	world.currentTick = tick;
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


struct RunResult
{
	int ticksRun = 0;
	double simulatedSeconds = 0;   // ticksRun times 0.1
	int spawned = 0;               // Cars created during the run, for all spawn nodes together
	int arrived = 0;               // Cars that have reached their final destination
	int missedSpawns = 0;
	int carsOnRoad = 0;            // Cars that are still driving when the run ended
	int collisions = 0;            // Number of collisions during the run
	int carsRemoved = 0;           // Cars removed after a collision

	double avgTravelTime = 0;	// Mean time from spawn to final destination translated into seconds
	double throughputPerHour = 0;	// The completed trips per simulated hour

	std::vector<Collision> collisionLog;	// Every collision of the run which is used for the reproducibility test
};


RunResult runSimulation(const Network& net, double ratePerMinute, int seed, int totalTicks, bool verbose)
{
	RunResult r;		// The results of the current run are filled at the end of the run

	rng.seed(seed);		// The same seed gives the same random numbers

	World world = makeWorld(ratePerMinute);

	for (int tick = 0; tick < totalTicks; ++tick)
	{
		simulateTick(net, world, tick);		// Spawning, movement and the collision check

		if (verbose && tick % 600 == 0)		// Runs once every 600 ticks or 60 simulated seconds
		{
			std::printf("Time: %.1f s | Cars on road: %zu | Arrived: %d | Missed spawns: %d\n", tick * tick_s, world.cars.size(), world.arrived, world.missedSpawns);
		}
	}


	r.ticksRun = totalTicks;		// Srote the results 
	r.simulatedSeconds = totalTicks * tick_s;		// Converts the ticks into simulated seconds
	r.collisionLog = world.collisions;
		

	// Adds up the number of cars that spawned at every spawn node
	r.spawned = 0;
	for (const SpawnNode& s : world.spawners)
	{
		r.spawned += s.spawned;
	}

	r.arrived = world.arrived;		// Storets the total number of cars that have reached their final destination
	
	r.avgTravelTime = (world.arrived > 0)
		? world.travelTimeSum / world.arrived : 0.0;


	r.throughputPerHour = (r.simulatedSeconds > 0)
		? (world.arrived / r.simulatedSeconds) * 3600.0 : 0.0;

	r.missedSpawns = world.missedSpawns;	// Stores the number of cars that were not able to spwn
	r.carsOnRoad = (int)world.cars.size();		// Stores how many caras are still on the road.
	r.collisions = (int)world.collisions.size();
	r.carsRemoved = world.removedByCrash;


	return r;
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

const bool run_tests = false;       // True: runs all the checks (set show_animation to false at the same time)
const bool run_benchmark = false;   // True: runs the benchmark and writes the results to a text file
const bool show_animation = true;   // True: shows the text animation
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
		std::getchar();
		watchSimulation(city, anim_rate, 1, anim_ticks);
	}

	return failures;
}