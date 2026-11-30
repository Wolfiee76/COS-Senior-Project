#pragma once
#include<vector>
#include "Network.h"


// Route planning FR3 - the streets that the cars drive
struct Route
{
	std::vector<int> streetIdx;	// Indexes into the streets of the road network
	double cost_s = 0;	// Overall free flow time of the route set in seconds.
};

Route findRoute(const Network& net, int origin, int destination);