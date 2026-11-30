#include "Random.h"
#include "Config.h"
#include <cmath>

std::mt19937 rng(42);      // Random generator; fixed seed gives the same results every run, which helps benchmarking


// This is how many ticccks passed before the next car appears.
int randomIntervalTicks(double ratePerMinute)
{

	if (ratePerMinute <= 0) return 1000000000;

	std::exponential_distribution<double> gap(ratePerMinute / 60.0);	// This is because the distibution needs to have the rate per second.
	int ticks = (int)std::lround(gap(rng) / tick_s);	// This is raandom gap converted into seconds.. The ticks are rounded to the nearest tick
	return ticks < 1 ? 1 : ticks;		// It's never less than 1 ticck
}


//----------------------------------------------------------------------------
//----------------------------------------------------------------------------


// Random final destination that is not a spawn node.
int randomDestination(int spawnNode, int nodeCount)
{
	std::uniform_int_distribution<int> pick(1, nodeCount - 1);	// One number less than the max amt of nodes
	int d = pick(rng);			// Picks random node from the 12
	return d >= spawnNode ? d + 1 : d;
}