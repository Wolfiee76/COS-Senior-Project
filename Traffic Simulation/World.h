#pragma once

#include <vector>
#include <set>
#include <utility>
#include "Routing.h"


// The data of the simulation it includes (FR2, FR4 & FR6) - spawn nodes, cars and collision logging

struct SpawnNode
{
	int node;		// The intersections - 1, 5, 6, or 12
	int nextSpawnTick;		// This is for when the next car is due
	int spawned = 0;	// How many cars got created by the node
};


//----------------------------------------------------------------------------
//----------------------------------------------------------------------------


struct Vehicle
{
	int id = 0;
	int spawnTick = 0;
	int destination = 0;
	Route route;			// The streets that the car needs to drive.
	int routeStep = 0;		// The street that the car is on. 0 for the first one.
	int street = -1;
	double x = 0;            // The position of the car along that street in meters (0 = the start of the street)
	double v = 0;            // The speed set in meters per second m/s
	double v0 = 0;           // The Desired speed in m/s; the street speed limiit of the current street
	bool active = true;

	bool crashed = false;			// Becomes true after a collision: the car is stationary until it is removed
	int crashTicksLeft = 0;			// Ticks until the car is removed
	bool ignoresLeader = false;		// Distracted driver who ignores the car ahead
};


//----------------------------------------------------------------------------
//----------------------------------------------------------------------------


struct Collision
{
	double timeSeconds;   // when it happened
	int carA, carB;       // the IDs of the two cars
	int street;           // the street of the car behind
};


//----------------------------------------------------------------------------
//----------------------------------------------------------------------------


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