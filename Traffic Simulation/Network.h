#pragma once
#include <string>
#include <vector>
#include "Config.h"



struct Street // Only one directed edge of the graph
{
	int from, to;		// The numbers of the intersections.
	double length_m;	// 500m or 1km depending which road
	double limit_kmh;	// The speed limit of the streets
	double freeFlowSeconds() const { return length_m / (limit_kmh / 3.6); }
};

// Helpers that are used by Network::printmMap
bool isHorizontalStreet(const Street& s);
char carChar(int n);
std::string lane(bool exists, bool goesRight, const std::vector<int>& cars);


struct Network
{
	int nodeCount;
	std::vector<Street> streets;                // This is for every directed edge of the graph.
	std::vector<std::vector<int>> outgoing;     // Outgoing[u] = indexes (into streets) of the streets leaving u.


	explicit Network(int n) : nodeCount(n), outgoing(n + 1) {}   // n + 1 allows us to use numbers from 1 to 12 and ignore 0.


	void addOneWay(int a, int b, double length_m, double limit_kmh);
	void addTwoWay(int a, int b, double length_m, double limit_kmh);
	int reachableFrom(int start) const;
	bool isStronglyConnected() const;
	bool hasEdge(int a, int b) const;
	int findStreet(int a, int b) const;
	void printMap(const std::vector<std::vector<int>>& cells = std::vector<std::vector<int>>(), int cols = 3) const;
};

// The road network of the thesis: 12 intersections and the 17 streets of Table 1
Network buildCity();