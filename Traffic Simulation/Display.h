#pragma once
#include <vector>
#include "Network.h"
#include "World.h"


// The display of the console

std::vector<int> carsPerStreet(const Network& net, const World& world);			// Number of cars on every street

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

std::vector<std::vector<int>> carsOnStreets(const Network& net, const World& world);		// How many cars are in each cell of every street

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

void clearScreen();		// Clears the console

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

void watchSimulation(const Network& net, double ratePerMinute, int seed, int totalTicks);		// Runs a simulation and draws the map with the number of cars on every street