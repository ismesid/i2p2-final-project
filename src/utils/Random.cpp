#include "utils/Random.h"

Random::Random(unsigned seed) : engine(seed) {}

void Random::seed(unsigned value) { engine.seed(value); }

int Random::range(int low, int high) {
    std::uniform_int_distribution<int> dist(low, high);
    return dist(engine);
}

double Random::real(double low, double high) {
    std::uniform_real_distribution<double> dist(low, high);
    return dist(engine);
}
