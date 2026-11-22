#include "utils/Cooldown.h"

Cooldown::Cooldown(double totalSeconds) : totalTime(totalSeconds) {}

void Cooldown::start() { remainingTime = totalTime; }

void Cooldown::start(double seconds) {
    totalTime = seconds;
    remainingTime = seconds;
}

void Cooldown::update(double dt) {
    if (remainingTime > 0) {
        remainingTime -= dt;
        if (remainingTime < 0) remainingTime = 0;
    }
}

void Cooldown::reset() { remainingTime = 0; }

bool Cooldown::ready() const { return remainingTime <= 0; }
double Cooldown::remaining() const { return remainingTime; }
double Cooldown::total() const { return totalTime; }

double Cooldown::ratio() const {
    if (totalTime <= 0) return 0;
    return remainingTime / totalTime;
}
