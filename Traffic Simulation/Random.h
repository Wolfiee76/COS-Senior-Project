#pragma once
#include <random>


extern std::mt19937 rng(42);      // Random generator; fixed seed gives the same results every run, which helps benchmarking

// This is how many ticccks passed before the next car appears.
int randomIntervalTicks(double ratePerMinute);

// Random final destination that is not a spawn node.
int randomDestination(int spawnNode, int nodeCount);