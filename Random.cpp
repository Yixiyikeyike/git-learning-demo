// ==========================================
//  Random.cpp
// ==========================================

#include "Random.h"

Random::Random(unsigned int seed) : engine(seed), seedValue(seed) {}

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
