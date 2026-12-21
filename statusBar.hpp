#pragma once
#include "raylib.h"

// Put this header just before main() in snake.cpp.

inline void drawHearts(int lives, float scale) {
    const char *heart[6] = {
        "0110110",
        "1111111",
        "1111111",
        "0111110",
        "0011100",
        "0001000"
    };

    int size = 3 * scale;
    if (size < 1) size = 1;

    for (int i = 0; i < 3; i++) {
        Color color = {66, 73, 98, 255};
        if (i < lives) color = {255, 85, 112, 255};

        int startX = 12 * scale + i * 9 * size;
        int startY = 7 * scale;
        for (int row = 0; row < 6; row++) {
            for (int col = 0; col < 7; col++) {
                if (heart[row][col] == '1') {
                    DrawRectangle(startX + col * size, startY + row * size,
                                  size, size, color);
                }
            }
        }
    }
}

inline void drawTimer(const char *name, int x, int width, float scale,
                      double timeLeft, double duration, Color color) {
    int font = 14 * scale;
    if (timeLeft <= 0) {
        timeLeft = 0;
        color = {144, 155, 182, 255};
    }
    else {
        // Flash during the last two seconds.
        if (timeLeft <= 2 && int(timeLeft * 4) % 2 == 0)
            color = WHITE;

        const char *label = TextFormat("%.1fs", timeLeft);
        int right = x + width - MeasureText(label, font);
        DrawText(label, right, 31 * scale, font, color);
    }

    DrawText(name, x, 31 * scale, font, color);
    int bar = width * timeLeft / duration;
    if (bar > width) bar = width;
    DrawRectangle(x, 49 * scale, width, 6 * scale, Color{56, 64, 88, 255});
    DrawRectangle(x, 49 * scale, bar, 6 * scale, color);
}

inline void drawStatusBar(int sw, int barH, float scale, int score,
                          int length, int speed, double gpuEnd, double rainbowEnd) {
    double now = GetTime();
    Color purple = {203, 156, 255, 255};
    Color green = {87, 232, 163, 255};

    DrawRectangle(0, 0, sw, barH, Color{21, 25, 43, 255});
    DrawRectangle(0, barH - 2, sw, 2, Color{80, 207, 194, 255});
    drawHearts(extraLives + 1, scale);

    int gap = 12 * scale;
    int col = sw / 5;
    int width = col - 2 * gap;
    int y = 7 * scale;
    int font = 18 * scale;
    DrawText(TextFormat("SCORE  %d", score), col + gap, y, font, GOLD);
    DrawText(TextFormat("LENGTH  %d", length), sw / 2, y, font, WHITE);
    DrawText(TextFormat("SPEED  %d", speed), 4 * col + gap, y, font, WHITE);

    drawTimer("GPU", gap, width, scale, gpuEnd - now, 8, SKYBLUE);
    drawTimer("Wand", col + gap, width, scale, wandUntil - now, 10, purple);
    drawTimer("Speed", 2 * col + gap, width, scale, speedUntil - now, 5, GOLD);
    drawTimer("Rainbow", 3 * col + gap, width, scale, rainbowEnd - now, 10, green);
    drawTimer("Shield", 4 * col + gap, width, scale, protectUntil - now, 3, ORANGE);

    if (waitingTurn)
        DrawText("Turn with WASD!", gap, 60 * scale, 15 * scale, ORANGE);
    if (now < gpuEnd)
        DrawText("[F] Grab   [WASD] Diagonal", sw * 46 / 100, 60 * scale, 14 * scale, SKYBLUE);
    if (now < wandUntil)
        DrawText("[E] Switch head", 4 * col + gap, 60 * scale, 14 * scale, purple);
}

inline void drawBoosterHint(int sw, int sh, int barH, float scale, int cell,
                            int rows, int cols, const SnakeSeg *snake,
                            int length, const Food &food) {
    if (waitingTurn || GetTime() >= msgUntil || length < 1) return;

    int font = 16 * scale;
    int pad = 7 * scale;
    int w = MeasureText(boosterMsg, font) + 2 * pad;
    int h = font + 2 * pad;
    if (w + 8 > sw) return;

    int startX = sw / 2 - cell * cols / 2;
    int startY = (sh + barH) / 2 - cell * rows / 2;
    int headX = startX + snake[0].y * cell + cell / 2;
    int headY = startY + snake[0].x * cell + cell / 2;

    int x = headX - w / 2;
    if (x < 4) x = 4;
    if (x + w > sw - 4) x = sw - 4 - w;

    // Try above, below, left and right of the head.
    int gap = cell / 2 + pad + 4;
    int posX[4] = {x, x, headX - gap - w, headX + gap};
    int posY[4] = {headY - gap - h, headY + gap, headY - h / 2, headY - h / 2};
    int best = -1;
    int least = length + 2;
    Rectangle item = {float(startX + food.y * cell), float(startY + food.x * cell),
                      float(cell), float(cell)};

    for (int i = 0; i < 4; i++) {
        if (posX[i] < 3 || posX[i] + w > sw - 3) continue;
        if (posY[i] < barH + 3 || posY[i] + h > sh - 3) continue;

        Rectangle box = {float(posX[i]), float(posY[i]), float(w), float(h)};
        int overlap = 0;
        if (CheckCollisionRecs(box, item)) overlap++;
        for (int j = 0; j < length; j++) {
            Rectangle part = {float(startX + snake[j].y * cell),
                              float(startY + snake[j].x * cell), float(cell), float(cell)};
            if (CheckCollisionRecs(box, part)) overlap++;
        }
        if (overlap < least) {
            least = overlap;
            best = i;
        }
        if (overlap == 0) break;
    }

    if (best == -1) return;
    x = posX[best];
    int y = posY[best];
    Color panel = {21, 25, 43, 240};
    DrawRectangle(x, y, w, h, panel);
    DrawText(boosterMsg, x + pad, y + pad, font, GOLD);

    if (best == 0 || best == 1) {
        int tip = headX;
        if (tip < x + 5) tip = x + 5;
        if (tip > x + w - 5) tip = x + w - 5;
        for (int i = 0; i < 4; i++) {
            int lineY = y + h + i;
            if (best == 1) lineY = y - i - 1;
            DrawRectangle(tip - 4 + i, lineY, 9 - 2 * i, 1, panel);
        }
    }
}

