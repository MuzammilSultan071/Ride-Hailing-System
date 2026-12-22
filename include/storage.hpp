#pragma once
#include "engine.hpp"
namespace ride {
void save(const Snapshot &, const std::string &);
Snapshot load(const std::string &);
Snapshot legacy(const std::string &);
std::string decimal(Money);
int distanceUnits(const std::string &);
} // namespace ride
