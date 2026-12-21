#pragma once

#include <string>

class InputManager;
class ResourceManager;

class NameInput {
public:
    enum class Result { None, Confirmed, Skipped };

    void open(const std::string& title);
    void close() { active = false; }
    bool isOpen() const { return active; }
    Result update(InputManager& input, double dt);
    void draw(ResourceManager& res) const;
    const std::string& text() const { return value; }

private:
    static constexpr double LOCK_SECONDS = 0.6;
    bool active = false;
    double elapsed = 0;
    std::string heading;
    std::string value;
};
