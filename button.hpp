#include <string>
#ifndef RAYLIB_H
#include "raylib.h"
#endif

class Button {
public:
    std::string texFile;
    Rectangle sourceRec, btnRec;
    Button(std::string texFile) :
        texFile(texFile) {}

    Texture2D tex;
    void init(float x, float y) {
        tex = LoadTexture(texFile.c_str());
        sourceRec = {0, 0, (float)tex.width, tex.height / 3.0f};
        btnRec = {x, y, (float)tex.width, tex.height / 3.0f};
    }

    int btnState;
    bool handle(float ratio) {
        Vector2 mousePoint = GetMousePosition();
        // Vector2 dpiScale = GetWindowScaleDPI();
        // mousePoint.x *= dpiScale.x;
        // mousePoint.y *= dpiScale.y;
        bool btnAction = false;

        if (CheckCollisionPointRec(mousePoint, scaleBounds(ratio))) {
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) btnState = 2;
            else btnState = 1;

            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) btnAction = true;
        } else btnState = 0;

        sourceRec.y = btnState * (tex.height / 3);
        return btnAction;
    }

    void render(float ratio) {
        DrawTexturePro(tex, sourceRec, scaleBounds(ratio), {0, 0}, 0, WHITE);
    }

    void unloadTex() {
        UnloadTexture(tex);
    }

private:
    Rectangle scaleBounds(float ratio) {
        return {btnRec.x * ratio,
                btnRec.y * ratio,
                btnRec.width * ratio,
                btnRec.height * ratio
        };
    }
};
