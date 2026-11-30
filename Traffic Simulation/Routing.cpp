#include "Routing.h"
#include <algorithm>


Route findRoute(const Network& net, int origin, int destination)
{
	if (origin < 1 || origin > net.nodeCount || destination < 1 || destination > net.nodeCount) return Route{};	// Empty route = no route

	std::vector<double> cost(net.nodeCount + 1, 1e18);        // Cheapest known cost in order to reach each node.
	std::vector<int> previousStreet(net.nodeCount + 1, -1);   // The street that is used to reacch each node.
	std::vector<bool> done(net.nodeCount + 1, false);         // The finalized node.
	cost[origin] = 0;

	while (true)
	{
		int u = -1;		// The node that was chosen this round. Its negatvie beccause none are found yet
		double lowestCost = 1e18;		// Lowest cost found so far
		for (int n = 1; n <= net.nodeCount; n++)	// Looks at every interseccton
		{
			if (!done[n] && cost[n] < lowestCost)
			{
				lowestCost = cost[n];
				u = n;	// New best ccandidate
			}
		}


		if (u == -1) break;		// Nothing reachable is left, meaning the search is finished
		done[u] = true;			// The cost is final and there's no cheaper way to exists in order to reacch it
		if (u == destination) break;	// The destination has the cheapest cost, meaning we can stop early

		for (int idx : net.outgoing[u])		// Looks at every street that is leaving u
		{
			int next = net.streets[idx].to;
			double newCost = cost[u] + net.streets[idx].freeFlowSeconds();

			if (newCost < cost[next])	// We might have new cheaper cost
			{
				cost[next] = newCost;		// Remember the new ccost
				previousStreet[next] = idx;
			}
		}
	}

	Route r;

	if (cost[destination] >= 1e18)
	{
		return r;		// Desintation never reached; empty route
	}

	int node = destination;

	while (node != origin)
	{
		int street = previousStreet[node];
		r.streetIdx.push_back(street);
		node = net.streets[street].from;
	}

	std::reverse(r.streetIdx.begin(), r.streetIdx.end());
	r.cost_s = cost[destination];
	return r;
}