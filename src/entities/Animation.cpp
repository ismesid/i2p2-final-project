#include "entities/Animation.h"

Animation::Animation(double fps) : frameTime(fps > 0 ? 1.0 / fps : 1.0) {}

void Animation::addFrame(ALLEGRO_BITMAP* frame) { frames.push_back(frame); }

void Animation::update(double dt) {
    if (frames.empty()) return;
    timer += dt;
    while (timer >= frameTime) {
        timer -= frameTime;
        index = (index + 1) % static_cast<int>(frames.size());
    }
}

void Animation::reset() {
    timer = 0;
    index = 0;
}

ALLEGRO_BITMAP* Animation::currentFrame() const {
    if (frames.empty()) return nullptr;
    return frames[index];
}

int Animation::frameIndex() const { return index; }
bool Animation::empty() const { return frames.empty(); }
