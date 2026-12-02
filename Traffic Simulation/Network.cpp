#include "Network.h"
#include <cstdio>
#include <cstdlib>



// Streets between neighbours in the same row are drawn horizontally, the others vertically
bool isHorizontalStreet(const Street& s) { return std::abs(s.from - s.to) == 1; }


// One character for a cell of the road: 'o' = one car, a digit = several cars, '+' = 10 or more
char carChar(int n) { return n == 1 ? 'o' : (n > 9 ? '+' : (char)('0' + n)); }

// One lane of a horizontal street; 'cars' holds the number of cars in each cell of the lane
std::string lane(bool exists, bool goesRight, const std::vector<int>& cars)
{
	if (!exists) return std::string(link_len, ' ');
	std::string s(link_len, road_char);

	if (goesRight) s.back() = '>';
	else s.front() = '<';

	for (size_t i = 0; i < cars.size() && i < s.size(); ++i)	// Draw the cars over the dots
		if (cars[i] > 0) s[i] = carChar(cars[i]);
	return s;
}



void Network::addOneWay(int a, int b, double length_m, double limit_kmh)
{
	if (a < 1 || a > nodeCount || b < 1 || b > nodeCount) return;	// Ignores the streets that use intersections which are non existent

	streets.push_back({ a, b, length_m, limit_kmh });    // This stores the street.
	outgoing[a].push_back((int)streets.size() - 1);    // This remembers the index for intersection a.
}

void Network::addTwoWay(int a, int b, double length_m, double limit_kmh)
{
	addOneWay(a, b, length_m, limit_kmh);	// a goes to b
	addOneWay(b, a, length_m, limit_kmh);	// b goes to a
}

int Network::reachableFrom(int start) const
{
	std::vector<bool> seen(nodeCount + 1, false);   // "seen[n]" becomes true once intersection n has been found
	std::vector<int> toVisit;                       // Intersections that need to be looked at.
	toVisit.push_back(start);
	seen[start] = true;
	int count = 0;

	while (!toVisit.empty())
	{
		int u = toVisit.back();      // Takes one intersection from the list
		toVisit.pop_back();
		++count;                     // It's reachable, so count it

		for (int idx : outgoing[u])		// Looks at every street before leaving it
		{
			int next = streets[idx].to;		// Where the street leads to?
			if (!seen[next])
			{
				seen[next] = true;
				toVisit.push_back(next);
			}
		}
	}

	return count;
}

// Are the streets strongly connected - every intersection can be reached from every other one.
bool Network::isStronglyConnected() const
{
	for (int n = 1; n <= nodeCount; n++)	// Tries every intersection as a start point
		if (reachableFrom(n) != nodeCount) return false;	// One of them can't reach everything, so no.
	return true;
}

// A street that goes from a to b?
bool Network::hasEdge(int a, int b) const
{
	return findStreet(a, b) != -1;
}

int Network::findStreet(int a, int b) const
{
	for (int idx : outgoing[a])
		if (streets[idx].to == b) return idx;
	return -1;
}

void Network::printMap(const std::vector<std::vector<int>>& cells, int cols) const
{
	// The cars in every cell of the street a->b (empty if there is no street or no data)
	auto cellsOn = [&](int a, int b) -> const std::vector<int>&
		{
			static const std::vector<int> none;
			int idx = findStreet(a, b);
			return (idx == -1 || cells.empty()) ? none : cells[idx];
		};

	int rows = nodeCount / cols;
	for (int r = 0; r < rows; ++r)
	{
		// One row of intersections. The lane going RIGHT is drawn next to them
		for (int c = 0; c < cols; ++c)
		{
			int n = r * cols + c + 1;
			std::printf("[%2d]", n);
			if (c < cols - 1)
				std::printf("%s", lane(hasEdge(n, n + 1), true, cellsOn(n, n + 1)).c_str());
		}
		std::printf("\n");

		// The lane going LEFT, one line below
		for (int c = 0; c < cols; ++c)
		{
			int n = r * cols + c + 1;
			std::printf("    ");
			if (c < cols - 1)
				std::printf("%s", lane(hasEdge(n + 1, n), false, cellsOn(n + 1, n)).c_str());
		}
		std::printf("\n");

		if (r < rows - 1)	// Vertical streets
		{
			for (int line = 0; line < link_rows; ++line)
			{
				for (int c = 0; c < cols; ++c)
				{
					int n = r * cols + c + 1;
					bool down = hasEdge(n, n + cols);
					bool up = hasEdge(n + cols, n);
					const std::vector<int>& downCells = cellsOn(n, n + cols);
					const std::vector<int>& upCells = cellsOn(n + cols, n);
					char d = !down ? ' ' : (line == link_rows - 1 ? 'v' : road_char);
					char u = !up ? ' ' : (line == 0 ? '^' : road_char);

					// Draw the cars over the dots of this line
					if (down && line < (int)downCells.size() && downCells[line] > 0) d = carChar(downCells[line]);
					if (up && line < (int)upCells.size() && upCells[line] > 0) u = carChar(upCells[line]);

					std::printf("%c  %c", d, u);
					if (c < cols - 1) std::printf("%*s", link_len, "");
				}
				std::printf("\n");
			}
		}
	}
}

// The road network of the thesis: 12 intersections and the 17 streets of Table 1
Network buildCity()
{
	Network city(12);

	city.addTwoWay(1, 2, 1000, 80);
	city.addOneWay(2, 3, 1000, 50);
	city.addOneWay(3, 6, 500, 30);
	city.addOneWay(6, 9, 500, 50);
	city.addOneWay(9, 12, 500, 30);
	city.addTwoWay(12, 11, 1000, 80);
	city.addOneWay(11, 10, 1000, 50);
	city.addOneWay(10, 7, 500, 50);
	city.addOneWay(7, 4, 500, 50);
	city.addOneWay(4, 1, 500, 50);
	city.addTwoWay(2, 5, 500, 40);
	city.addTwoWay(4, 5, 1000, 30);
	city.addTwoWay(5, 6, 1000, 30);
	city.addTwoWay(5, 8, 500, 30);
	city.addTwoWay(7, 8, 1000, 30);
	city.addTwoWay(8, 9, 1000, 30);
	city.addTwoWay(8, 11, 500, 40);

	return city;
}
