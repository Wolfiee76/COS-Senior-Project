#include "Collisions.h"
#include "Config.h"
#include "Movement.h"
#include <algorithm>

// Crashed car stops and stays stationary until the timer runs out
void crashCar(Vehicle& c)
{
	if (c.crashed) return;		// Car already crashed, keeps the timer running
	c.crashed = true;
	c.crashTicksLeft = 50;		// Crashed cars stay still fomr 5 seconds or (50 ticks of 0.1 seconds)
	c.v = 0;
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
	world.cars.erase(std::remove_if(world.cars.begin(), world.cars.end(), [](const Vehicle& c) { return !c.active; }), world.cars.end());
}