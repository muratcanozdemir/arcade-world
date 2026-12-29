#pragma once
#include <random>
#include <string>

struct RandGen {
	// A number from low to high, both included.
	int RandInt(int low, int high)
	{
		static std::mt19937 generator{ std::random_device{}() };
		return std::uniform_int_distribution<int>(low, high)(generator);
	}
};

inline std::string itoa(int n) { return std::to_string(n); }
