#pragma once
#include <vector>
#include "Network.h"
#include "World.h"


// FR5 - Time Steps (Time Simulation Loop)


// What one simulation produces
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

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

void simulateTick(const Network& net, World& world, int tick);		// One tick of the simulation - spawning, movement and collision checks

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

RunResult runSimulation(const Network& net, double ratePerMinute, int seed, int totalTicks, bool verbose);		// Full run of "totalTicks". Same seed produces the same run