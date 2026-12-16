// ==========================================
//  Random.cpp
// ==========================================

#include "Random.h"
#include <chrono>

Random::Random()
    : engine(static_cast<unsigned int>(
          std::chrono::steady_clock::now().time_since_epoch().count())) {}

Random::Random(unsigned int seed) : engine(seed) {}

int Random::nextInt(int min, int max) {
    if (min >= max) return min;
    std::uniform_int_distribution<int> distribution(min, max);
    return distribution(engine);
}

bool Random::chance(int percent) {
    if (percent <= 0) return false;
    if (percent >= 100) return true;
    return nextInt(0, 99) < percent;
}
