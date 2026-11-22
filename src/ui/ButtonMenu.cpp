#include "ui/ButtonMenu.h"

#include "core/InputManager.h"

#include <allegro5/allegro_primitives.h>

void ButtonMenu::addButton(const Button& b) { buttons.push_back(b); }
Button& ButtonMenu::button(int index) { return buttons[index]; }
int ButtonMenu::count() const { return static_cast<int>(buttons.size()); }

int ButtonMenu::update(const InputManager& input) {
    if (buttons.empty()) return -1;
    if (pressedTimer > 0) pressedTimer -= 1.0 / 60;

    // 鍵盤：上下（或左右）移動
    if (input.menuUp() || input.menuLeft()) move(-1);
    if (input.menuDown() || input.menuRight()) move(1);

    // 滑鼠：只有「真的移動」時才改變選擇，避免停著不動的游標蓋掉鍵盤選擇
    int hovered = -1;
    for (int i = 0; i < count(); i++) {
        if (buttons[i].enabled() && buttons[i].contains(input.mouseX(), input.mouseY())) hovered = i;
    }
    if (input.mouseMoved() && hovered >= 0) selectedIndex = hovered;

    bool confirm = input.menuConfirm() || (input.mouseClicked() && hovered >= 0);
    if (input.mouseClicked() && hovered >= 0) selectedIndex = hovered;
    if (confirm && buttons[selectedIndex].enabled()) {
        pressedTimer = 0.15;
        return selectedIndex;
    }
    return -1;
}

void ButtonMenu::draw(ResourceManager& resources) const {
    for (int i = 0; i < count(); i++) {
        bool hovered = (i == selectedIndex);
        buttons[i].draw(resources, hovered, hovered && pressedTimer > 0);
    }
    // 目前選到的按鈕左邊畫一個金色箭頭，鍵盤操作時比較清楚
    if (selectedIndex >= 0 && selectedIndex < count()) {
        const Rect& r = buttons[selectedIndex].rect();
        float cy = static_cast<float>(r.y + r.h / 2);
        float x = static_cast<float>(r.x) - 14;
        al_draw_filled_triangle(x - 22, cy - 16, x - 22, cy + 16, x, cy, al_map_rgb(255, 210, 70));
        al_draw_triangle(x - 22, cy - 16, x - 22, cy + 16, x, cy, al_map_rgb(70, 30, 10), 2);
    }
}

int ButtonMenu::selected() const { return selectedIndex; }

void ButtonMenu::setSelected(int index) {
    if (index >= 0 && index < count()) selectedIndex = index;
}

void ButtonMenu::move(int step) {
    int n = count();
    for (int tries = 0; tries < n; tries++) {
        selectedIndex = (selectedIndex + step + n) % n;
        if (buttons[selectedIndex].enabled()) return;
    }
}
