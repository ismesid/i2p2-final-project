#include "core/InputManager.h"

InputManager::InputManager() {
    for (int i = 0; i < ALLEGRO_KEY_MAX; i++) {
        keyDown[i] = false;
        keyPressed[i] = false;
    }
}

void InputManager::handleEvent(const ALLEGRO_EVENT& event) {
    if (!realInputEnabled) return;

    switch (event.type) {
    case ALLEGRO_EVENT_KEY_CHAR:
        if (!event.keyboard.repeat && event.keyboard.unichar >= 32 && event.keyboard.unichar <= 126)
            typed += static_cast<char>(event.keyboard.unichar);
        break;
    case ALLEGRO_EVENT_KEY_DOWN:
        setKey(event.keyboard.keycode, true);
        break;
    case ALLEGRO_EVENT_KEY_UP:
        setKey(event.keyboard.keycode, false);
        break;
    case ALLEGRO_EVENT_MOUSE_AXES:
        mousePosX = event.mouse.x;
        mousePosY = event.mouse.y;
        mouseMovedFlag = true;
        break;
    case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
        mousePosX = event.mouse.x;
        mousePosY = event.mouse.y;
        if (event.mouse.button == 1) {
            mouseClickedFlag = true;
            mouseHeldFlag = true;
        }
        break;
    case ALLEGRO_EVENT_MOUSE_BUTTON_UP:
        if (event.mouse.button == 1) mouseHeldFlag = false;
        break;
    case ALLEGRO_EVENT_DISPLAY_SWITCH_OUT:
        // 切出視窗時可能收不到放開按鍵的事件。
        for (bool& down : keyDown) down = false;
        mouseHeldFlag = false;
        endFrame();
        mousePosX = -1;
        mousePosY = -1;
        break;
    default:
        break;
    }
}

void InputManager::injectText(const std::string& text) {
    for (unsigned char c : text) {
        if (c >= 32 && c <= 126) typed += static_cast<char>(c);
    }
}

void InputManager::endFrame() {
    typed.clear();
    for (int i = 0; i < ALLEGRO_KEY_MAX; i++) keyPressed[i] = false;
    anyPressed = false;
    mouseMovedFlag = false;
    mouseClickedFlag = false;
}

void InputManager::setKey(int keycode, bool down) {
    if (keycode <= 0 || keycode >= ALLEGRO_KEY_MAX) return;
    if (down && !keyDown[keycode]) {
        keyPressed[keycode] = true;
        anyPressed = true;
    }
    keyDown[keycode] = down;
}

// 按鍵對照表（proposal §9）：P1 = WASD + F/G/H，P2 = 方向鍵 + , . /
int InputManager::keyFor(int player, Action action) {
    if (player == 1) {
        switch (action) {
        case Action::Up: return ALLEGRO_KEY_W;
        case Action::Down: return ALLEGRO_KEY_S;
        case Action::Left: return ALLEGRO_KEY_A;
        case Action::Right: return ALLEGRO_KEY_D;
        case Action::Action1: return ALLEGRO_KEY_F;
        case Action::Action2: return ALLEGRO_KEY_G;
        case Action::Action3: return ALLEGRO_KEY_H;
        }
    } else {
        switch (action) {
        case Action::Up: return ALLEGRO_KEY_UP;
        case Action::Down: return ALLEGRO_KEY_DOWN;
        case Action::Left: return ALLEGRO_KEY_LEFT;
        case Action::Right: return ALLEGRO_KEY_RIGHT;
        case Action::Action1: return ALLEGRO_KEY_COMMA;
        case Action::Action2: return ALLEGRO_KEY_FULLSTOP;
        case Action::Action3: return ALLEGRO_KEY_SLASH;
        }
    }
    return 0;
}

bool InputManager::isDown(int player, Action action) const { return keyDown[keyFor(player, action)]; }
bool InputManager::wasPressed(int player, Action action) const { return keyPressed[keyFor(player, action)]; }

bool InputManager::menuUp() const { return wasPressed(1, Action::Up) || wasPressed(2, Action::Up); }
bool InputManager::menuDown() const { return wasPressed(1, Action::Down) || wasPressed(2, Action::Down); }
bool InputManager::menuLeft() const { return wasPressed(1, Action::Left) || wasPressed(2, Action::Left); }
bool InputManager::menuRight() const { return wasPressed(1, Action::Right) || wasPressed(2, Action::Right); }

bool InputManager::menuConfirm() const {
    return wasPressed(1, Action::Action1) || wasPressed(2, Action::Action1) || keyPressed[ALLEGRO_KEY_ENTER] ||
           keyPressed[ALLEGRO_KEY_PAD_ENTER] || keyPressed[ALLEGRO_KEY_SPACE];
}

bool InputManager::backPressed() const { return keyPressed[ALLEGRO_KEY_ESCAPE]; }
bool InputManager::anyKeyPressed() const { return anyPressed; }

bool InputManager::wasKeyPressed(int keycode) const {
    if (keycode <= 0 || keycode >= ALLEGRO_KEY_MAX) return false;
    return keyPressed[keycode];
}

int InputManager::mouseX() const { return mousePosX; }
int InputManager::mouseY() const { return mousePosY; }
bool InputManager::mouseMoved() const { return mouseMovedFlag; }
bool InputManager::mouseClicked() const { return mouseClickedFlag; }
bool InputManager::mouseHeld() const { return mouseHeldFlag; }

void InputManager::injectKey(int keycode, bool down) { setKey(keycode, down); }
void InputManager::setRealInputEnabled(bool enabled) { realInputEnabled = enabled; }

std::string InputManager::keyLabel(int player, Action action) {
    // 和 keyFor() 是同一份對照（proposal §9），改鍵時兩邊要一起改
    if (player == 1) {
        switch (action) {
        case Action::Up: return "W";
        case Action::Down: return "S";
        case Action::Left: return "A";
        case Action::Right: return "D";
        case Action::Action1: return "F";
        case Action::Action2: return "G";
        case Action::Action3: return "H";
        }
    } else {
        switch (action) {
        case Action::Up: return "↑";
        case Action::Down: return "↓";
        case Action::Left: return "←";
        case Action::Right: return "→";
        case Action::Action1: return ",";
        case Action::Action2: return ".";
        case Action::Action3: return "/";
        }
    }
    return "?";
}

int InputManager::debugKeyCode(const std::string& name) {
    if (name == "BACKSPACE") return ALLEGRO_KEY_BACKSPACE;
    if (name == "ESC") return ALLEGRO_KEY_ESCAPE;
    if (name == "ENTER") return ALLEGRO_KEY_ENTER;
    if (name == "SPACE") return ALLEGRO_KEY_SPACE;
    if (name.size() >= 4 && name[0] == 'P' && (name[1] == '1' || name[1] == '2') && name[2] == '_') {
        int player = name[1] - '0';
        std::string act = name.substr(3);
        if (act == "UP") return keyFor(player, Action::Up);
        if (act == "DOWN") return keyFor(player, Action::Down);
        if (act == "LEFT") return keyFor(player, Action::Left);
        if (act == "RIGHT") return keyFor(player, Action::Right);
        if (act == "A1") return keyFor(player, Action::Action1);
        if (act == "A2") return keyFor(player, Action::Action2);
        if (act == "A3") return keyFor(player, Action::Action3);
    }
    // 單一數字（例如 "1"、"2"）給除錯鍵用
    if (name.size() == 1 && name[0] >= '0' && name[0] <= '9') return ALLEGRO_KEY_0 + (name[0] - '0');
    return -1;
}
