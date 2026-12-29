#ifndef RAYLIB_H
#include "raylib.h"
#endif

class RadioButton {
public:
    RadioButton(float x, float y, int opCnt) : x(x), y(y), opCnt(opCnt) {};
    
    float x, y;
    int opCnt;
    void init(const char **ops) {
        options = new const char*[opCnt];
        centers = new Vector2[opCnt];
        for (int i = 0 ; i < opCnt ; i ++) {
            options[i] = ops[i];
            centers[i] = {(x + radius), (y + radius + i * 50)};
        }
    }


    int handle(float ratio) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            Vector2 mousePos = GetMousePosition();
            for (int i = 0 ; i < opCnt ; i ++) {
                if (CheckCollisionPointCircle(mousePos, scale(centers[i], ratio), radius * ratio)) {
                    selected = i;
                    return selected;
                }
            }
        }
        return selected;
    }

    void render(float ratio) {
        for (int i = 0 ; i < opCnt ; i ++) {
            DrawCircleV(scale(centers[i], ratio), radius * ratio, GRAY);
            DrawText(options[i], (x + radius * 2 + 10) * ratio, (y + 50 * i) * ratio, 30 * ratio, BLACK);
            if (i == selected) DrawCircleV(scale(centers[i], ratio), (radius - 5) * ratio, SKYBLUE);
        }
    }

    void freeMem() {
        delete[] centers;
        delete[] options;
    }

private:
    Vector2 *centers = nullptr;
    const char **options = nullptr;
    float radius = 10;
    int selected = 0;
    Vector2 scale(Vector2 v, float ratio) {
        return {v.x * ratio, v.y * ratio};
    }
};
