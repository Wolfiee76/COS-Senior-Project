#pragma once

#include <vector>
#include "Network.h"
#include "World.h"


// The spawning of vehicles FR2

World makeWorld(double ratePerMinute);		// Makes the 4 spawn nodes (1, 5, 6, 12). Eacch has its own random spawn time


//----------------------------------------------------------------------------
//----------------------------------------------------------------------------


bool streetHasRoom(const std::vector<Vehicle>& cars, int streetIdx);	// Is there room at the start of the street for a new car?


//----------------------------------------------------------------------------
//----------------------------------------------------------------------------


void spawnStep(const Network& net, World& world, int tick);		// Runs once per tick: every spawn node whose time has come tries to create a car