#pragma once
#include <vector>
#include "Network.h"
#include "World.h"

// Vehicle Movement FR4

double idm(double v, double v0, bool hasLeader, double gap, double leaderV);	// IDM: the acceleration of a car from its own speed, its desired speed and the car ahead

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

bool findLeader(const Network& net, const std::vector<Vehicle>& cars, int me, double& gap, double& leaderSpeed, int* leaderIndex = nullptr);	// Finds the car ahead of car number 'me': on the same street, otherwise on the next street of its route.

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

void moveStep(const Network& net, World& world);		// One movement step for all cars