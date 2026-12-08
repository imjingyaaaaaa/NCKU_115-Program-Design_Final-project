// This file is modified from a Raylib example by Claude Sonnet 5.5 and have been modified by swanjeng.
#include <string>

#ifndef RAYLIB_H
#include "raylib.h"
#endif

class TextBox {
public:
    TextBox(float x, float y, size_t maxChars, bool numericOnly = false)
        : bounds{x, y, 225, 50},
        maxChars(maxChars),
        numericOnly(numericOnly) {}

    Rectangle bounds;

    void handle(float ratio) {
        updateFocus(ratio);
        if (!focused) return;

        appendTypedChars();
        if (IsKeyPressed(KEY_BACKSPACE) && !text.empty()) text.pop_back();
    }

    void render(float ratio) {
        DrawRectangleRec(scaleBounds(ratio), LIGHTGRAY);
        DrawRectangleLinesEx(scaleBounds(ratio), ratio, focused ? RED : DARKGRAY);
        DrawText(
            text.c_str(),
            (int)((bounds.x + 5) * ratio),
            (int)((bounds.y + 8) * ratio),
            40 * ratio,
            focused ? MAROON : GRAY
        );
    }

    std::string getVal() {
        return text;
    }


private:
    size_t maxChars;
    bool numericOnly;
    std::string text;
    bool focused = false;

    void updateFocus(float ratio) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mousePoint = GetMousePosition();
            // Vector2 dpiScale = GetWindowScaleDPI();
            // mousePoint.x *= dpiScale.x;
            // mousePoint.y *= dpiScale.y;
            focused = CheckCollisionPointRec(mousePoint, scaleBounds(ratio));
        }
    }

    void appendTypedChars() {
        for (int key = GetCharPressed(); key > 0; key = GetCharPressed()) {
            if (text.size() < maxChars && isAcceptedChar(key)) {
                text.push_back((char)(key));
            }
        }
    }

    bool isAcceptedChar(int key) {
        if (numericOnly) return key >= '0' && key <= '9';
        return key >= ' ' && key <= '~';
    }

    Rectangle scaleBounds(float ratio) {
        return {bounds.x * ratio, 
                bounds.y * ratio, 
                bounds.width * ratio, 
                bounds.height * ratio
        };
    }
};