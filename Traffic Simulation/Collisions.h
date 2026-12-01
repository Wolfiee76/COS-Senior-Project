#pragma once
#include "Network.h"
#include "World.h"

// Collision Detection (FR6)


void crashCar(Vehicle& c);		// Crashed car stops and stays stationary until the timer runs out

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

void collisionStep(const Network& net, World& world, int tick);		// Runtime - once per tick after the cars have moved. Detects new collisions, records them and removes the cars