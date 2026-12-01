#include "Simulation.h"
#include "Config.h"
#include "Random.h"
#include "Spawning.h"
#include "Movement.h"
#include "Collisions.h"
#include <cstdio>


// One tick of the simulation
void simulateTick(const Network& net, World& world, int tick)
{
	spawnStep(net, world, tick);
	moveStep(net, world);
	collisionStep(net, world, tick);

	world.currentTick = tick;
}

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

RunResult runSimulation(const Network& net, double ratePerMinute, int seed, int totalTicks, bool verbose)	// Full run of "totalTicks". Same seed produces the same run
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