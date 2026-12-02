#include "Tests.h"
#include "TestChecks.h"
#include "Routing.h"
#include <cmath>
#include <vector>
#include <cstdio>


// Test helper - it does the route from "from" to "to" in order to pass the expeted intersections
bool routeIs(const Network& net, int from, int to, const std::vector<int>& expectedNodes, long expectedSeconds)
{
	Route r = findRoute(net, from, to);
	std::vector<int> nodes = { from };                        // The intersections that the route passes, starting at the origin
	for (int idx : r.streetIdx) nodes.push_back(net.streets[idx].to);   // Each street adds the intersection which it leads to
	return nodes == expectedNodes && std::lround(r.cost_s) == expectedSeconds;
}

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

	void testRoadNetwork(const Network& city)
	{
		std::printf("\n FR1: Road Representation \n");
		// FR1 – Road Representation

		// Test to see if everything is met and in order.
		check("12 intersections", city.nodeCount == 12);
		check("26 directed edges", city.streets.size() == 26);
		check("Network is strongly connected", city.isStronglyConnected());
		check("2->3 exists (one-way)", city.hasEdge(2, 3));
		check("3->2 does not exist", !city.hasEdge(3, 2));

		// A negative test - 1->2->3 must NOT count as strongly connected
		Network chain(3);
		chain.addOneWay(1, 2, 500, 50);
		chain.addOneWay(2, 3, 500, 50);
		check("One-way chain is not strongly connected", !chain.isStronglyConnected());
	}

	void testRouting(const Network& city)
	{
		std::printf("\n FR3: Route Planning \n");
		// FR3 - Route Planning 

		// Check expected routes from Table 1.
		check("Route 1->12", routeIs(city, 1, 12, { 1, 2, 5, 8, 11, 12 }, 240));
		check("Route 12->1", routeIs(city, 12, 1, { 12, 11, 10, 7, 4, 1 }, 225));
		check("Route 1->3", routeIs(city, 1, 3, { 1, 2, 3 }, 117));
		check("Route 3->1 (one-way streets force the long way)", routeIs(city, 3, 1, { 3, 6, 5, 2, 1 }, 270));
		check("Route 10->3", routeIs(city, 10, 3, { 10, 7, 4, 1, 2, 3 }, 225));

		// Check that all possible routes are valid chains of real streets.
		bool allValid = true;    // This is always true unless a route is broken

		for (int from = 1; from <= 12; ++from)
			for (int to = 1; to <= 12; ++to)
			{
				if (from == to) continue;        // A car never goes from an intersection to itself

				Route r = findRoute(city, from, to);

				if (r.streetIdx.empty()) { allValid = false; continue; }            // If no route then failure
				if (city.streets[r.streetIdx.front()].from != from) allValid = false;    // The first street should start at the spawn point
				if (city.streets[r.streetIdx.back()].to != to) allValid = false;        // Last street should end at the final destination point

				for (size_t i = 1; i < r.streetIdx.size(); i++)
					if (city.streets[r.streetIdx[i]].from != city.streets[r.streetIdx[i - 1]].to)
						allValid = false;
			}

		check("All 132 routes are valid chains of real streets", allValid);
	}
