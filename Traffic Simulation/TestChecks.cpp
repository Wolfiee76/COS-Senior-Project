#include <cstdio>
#include "TestChecks.h"


// This is the checker that sees if all functional requirements pass or fail
int failures = 0;
void check(const char* name, bool ok)
{
	std::printf("[%s] %s\n", ok ? "Pass" : "Fail", name);
	if (!ok) ++failures;
}