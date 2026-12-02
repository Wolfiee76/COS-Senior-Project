#pragma once
#include <vector>
#include "Network.h"

void runBenchmark(const Network& net, const std::vector<double>& rates, const std::vector<int>& seeds, int totalTicks, const char* fileName);		// Benchmark runner. Runs every spawn rate with every seed and writes the result in a text file