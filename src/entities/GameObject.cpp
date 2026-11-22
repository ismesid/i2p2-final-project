#include "entities/GameObject.h"

Vec2 GameObject::position() const { return pos; }
void GameObject::setPosition(const Vec2& p) { pos = p; }
double GameObject::sortY() const { return pos.y; }
bool GameObject::isAlive() const { return alive; }
void GameObject::kill() { alive = false; }
