#pragma once
#include "Network.h"

// The automated checks, one function per requirement
void testRoadNetwork(const Network& city);	// FR1

void testSpawning(const Network& city);		// FR2

void testRouting(const Network& city);		// FR3

void testMovement(const Network& city);		// FR4

void testTimeSteps(const Network& city);	// FR5

void testCollisions(const Network& city);	// FR6

void testBenchmark(const Network& city);	// FR7

void testPerformance(const Network& city);	// NFR1

void testWrongData(const Network& city);	// Wrong or missing data