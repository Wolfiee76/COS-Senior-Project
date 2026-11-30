#pragma once


// This is for the size of the streets once the program runs
const int link_len = 24;   // Length of a horizontal street using characters.
const int link_rows = 6;   // Length of a vertical street, uses lines as length.
const char road_char = '.';   // What the road uses to be drawn.
const double tick_s = 0.1;     // One tick is equal to 0.1 seconds


//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
		

// Vehicles and IDM
const double car_length = 4.5;	// The car length in meters
const double min_gap = 2.0;	// The safe gap between 2 cars
const double a_max = 1.5;        // The max acceleration (m/s^2)
const double b_comf = 2.0;       // The comfortable braking (m/s^2)
const double t_headway = 1.5;    // Desired time headway (s)
const double gap_floor = 0.1;    // The smallest gap the formula uses (m). It presvents division by zero