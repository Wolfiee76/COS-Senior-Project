// Traffic simulation: the main program. It chooses the run mode and calls the components.

#include <cstdio>
#include <vector>

#include "Network.h"
#include "TestChecks.h"
#include "Tests.h"
#include "Benchmark.h"
#include "Display.h"

// ADDITIONAL SETTINGS FOR THE SIMULATION (change these before building)

const bool run_tests = false;       // True: runs all the checks (set show_animation to false at the same time)
const bool run_benchmark = false;   // True: runs the benchmark and writes the results to a text file
const bool show_animation = true;   // True: shows the text animation
const bool demo_mode = true;        // True: small settings for a quick demo; false: the full settings for the thesis

const double anim_rate = 15.0;      // Spawn rate of the animation (cars per minute per node)
const int anim_ticks = 3600;        // 3600 ticks = 6 simulated minutes


// The Main Function
int main()
{
	Network city = buildCity();		// The 12 intersections and the 17 streets of Table 1

	if (run_tests)
	{
		testRoadNetwork(city);		// FR1
		testSpawning(city);			// FR2
		testRouting(city);			// FR3
		testMovement(city);			// FR4
		testTimeSteps(city);		// FR5
		testCollisions(city);		// FR6
		testBenchmark(city);		// FR7
		testPerformance(city);		// NFR1
		testWrongData(city);		// Wrong or missing data

		std::printf("\nTests finished. Failures: %d\n", failures);
	}

	if (run_benchmark)
	{
		std::vector<double> rates = { 1.0, 2.0, 5.0, 10.0, 15.0, 20.0 };	// The full settings
		std::vector<int> seeds = { 1, 2, 3, 4, 5 };

		int ticks = 36000;		// One simulated hour per run
		const char* fileName = "benchmark_results.txt";

		if (demo_mode)		// Settings for the actual demo
		{
			rates = { 1.0, 5.0, 10.0 };
			seeds = { 1, 2 };
			ticks = 6000;	// Ten simulated minutes per run
			fileName = "demo_results.txt";	// Not the same file as the thesis results
		}

		std::printf("Running the benchmark, please wait...\n");
		runBenchmark(city, rates, seeds, ticks, fileName);
		std::printf("Finished. Results can be found in %s\n", fileName);
	}

	if (show_animation)
	{
		city.printMap();	// Displays the empty network
		std::printf("\nPress Enter to start the simulation...");
		(void)std::getchar();
		watchSimulation(city, anim_rate, 1, anim_ticks);
	}

	return failures;
}