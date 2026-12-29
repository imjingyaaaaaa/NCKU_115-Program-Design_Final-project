#include "raylib.h"
#include "enums.hpp"
#include "button.hpp"
#include "textBox.hpp"
#include "radioButton.hpp"
#include <iostream>
#include <algorithm>
#include <vector>
using namespace std;

typedef struct {
    int x;
    int y;
} SnakeSeg;


typedef struct {
    int x;
    int y;
    Kind kind;
    int blocking; // same definition as enum Dir
    int escapes;
    int waitSteps;
} Food;

// Code by AI: Store short-lived rainbow particles in game-local state.
typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    double expiresAt;
    Color color;
} RainbowParticle;

// Double-headed snake timer
double wandUntil = 0;
// Tongue grab variables
constexpr int tongueRange = 4;
constexpr double tongueDuration = 0.6;

double tongueUntil = 0;
bool tongueLocked = false;
SnakeSeg tongueTip = {};

void drawMap(mapObj *map, int mapRow, int mapCol, int pixelSize, int screenWidth, int screenHeight) {
    float startX = screenWidth / 2 - pixelSize * mapCol / 2.0;
    float startY = screenHeight / 2 - pixelSize * mapRow / 2.0;
    for (int i = 0; i <= mapRow; i++) {
        DrawLine(
            startX,
            startY + i * pixelSize,
            startX + pixelSize * mapCol,
            startY + i * pixelSize,
            LIGHTGRAY
        );
    }
    for (int i = 0; i <= mapCol; i++) {
        DrawLine(
            startX + i * pixelSize,
            startY,
            startX + i * pixelSize,
            startY + pixelSize * mapRow,
            LIGHTGRAY
        );
    }

    for (int i = 0 ; i < mapRow ; i ++) {
        for (int j = 0 ; j < mapCol ; j ++) {
            if (map[i * mapCol + j] == mapObj::WALL) {
                DrawRectangle(startX + j * pixelSize,
                              startY + i * pixelSize,
                              pixelSize,
                              pixelSize,
                              PINK);
            }
        }
    }
}

// directionTo() and GetBodyTexture() are written by Claude 5.5 Sonnet and have been modified by swanjeng.
Dir DirectionTo(const SnakeSeg &center, const SnakeSeg &other) {
    if (other.x < center.x) return Dir::UP;
    if (other.x > center.x) return Dir::DOWN;
    if (other.y < center.y) return Dir::LEFT;
    return Dir::RIGHT;
}

// Reverse the snake and update its movement direction
void reverseSnake(SnakeSeg *snake, int snakeLen, Dir &snakeDir) {

    // Reverse the order of snake segments
    std::reverse(snake, snake + snakeLen);

    // Calculate the new movement direction
    snakeDir = DirectionTo(snake[1], snake[0]);
}

int GetBodyTexture(const SnakeSeg &prev, const SnakeSeg &cur, const SnakeSeg &next) {
    switch (DirectionTo(cur, prev) | DirectionTo(cur, next)) {
        case Dir::UP | Dir::DOWN:    return 5;
        case Dir::LEFT | Dir::UP:    return 6;
        case Dir::RIGHT | Dir::UP:   return 7;
        case Dir::LEFT | Dir::DOWN:  return 8;
        case Dir::RIGHT | Dir::DOWN: return 9;
        default:           return 4;  // LEFT | RIGHT
    }
}


// Code by AI: Render normal, overclock, and flowing rainbow snake appearances.
void drawSnake(SnakeSeg *snake, int snakeLen, Texture2D snakeTex[14],
        int mapRow, int mapCol, int pixelSize,
        int screenWidth, int screenHeight, ColorMode colorMode,
        bool overclockActive, bool rainbowActive) {

    Color color;
    switch (colorMode) {
        case ColorMode::NORMAL:
            color = GREEN;
            break;
        case ColorMode::GRAPE:
            color = VIOLET;
            break;
        default:
            break;
    }
    // Code by AI: Give the overclocked snake a dark base for its neon circuit pattern.
    if (overclockActive && !rainbowActive) color = {8, 12, 10, 255};

    float startX = screenWidth / 2 - pixelSize * mapCol / 2.0;
    float startY = screenHeight / 2 - pixelSize * mapRow / 2.0;

    // Code by AI: Draw a soft glow and a trailing afterimage before the snake.
    if (overclockActive) {
        float trailX = (snake[1].y - snake[0].y) * pixelSize * 0.45f;
        float trailY = (snake[1].x - snake[0].x) * pixelSize * 0.45f;
        for (int i = 0; i < snakeLen; i++) {
            float x = startX + snake[i].y * pixelSize;
            float y = startY + snake[i].x * pixelSize;
            DrawRectangle((int)(x + trailX), (int)(y + trailY),
                          pixelSize, pixelSize, {57, 255, 20, 70});
            DrawRectangle((int)x - 2, (int)y - 2,
                          pixelSize + 4, pixelSize + 4, {57, 255, 20, 45});
        }
    }

    Texture2D tex;
    for (int i = 1; i < snakeLen; i++) {
    SnakeSeg a = snake[i - 1];
    SnakeSeg b = snake[i];

    if (a.x == b.x || a.y == b.y)
        continue;

    DrawLineEx(
        {startX + (a.y + 0.5f) * pixelSize,
         startY + (a.x + 0.5f) * pixelSize},

        {startX + (b.y + 0.5f) * pixelSize,
         startY + (b.x + 0.5f) * pixelSize},

        pixelSize * 0.55f,
        color
    );
    }
    
    if (snake[1].x - snake[0].x == 1) tex = snakeTex[0];
    else if (snake[1].x - snake[0].x == -1) tex = snakeTex[1];
    else if (snake[1].y - snake[0].y == 1) tex = snakeTex[2];
    else tex = snakeTex[3];
    Rectangle src = {0, 0, (float)tex.width, (float)tex.height},
        dest = {startX + snake[0].y * pixelSize,
                startY + snake[0].x * pixelSize,
                (float)pixelSize,
                (float)pixelSize};
    // Code by AI: Animate the hue by segment index and elapsed time.
    Color segmentColor = rainbowActive
        ? ColorFromHSV((float)(GetTime() * 90.0), 0.9f, 1.0f)
        : color;
    DrawTexturePro(tex, src, dest, {0, 0}, 0, segmentColor);

    for (int i = 1; i < snakeLen - 1; i++) {
        tex = snakeTex[GetBodyTexture(snake[i - 1], snake[i], snake[i + 1])];
        dest = {startX + snake[i].y * pixelSize,
                startY + snake[i].x * pixelSize,
                (float)pixelSize,
                (float)pixelSize};
        segmentColor = rainbowActive
            ? ColorFromHSV((float)(GetTime() * 90.0 +
                          i * 360.0 / snakeLen), 0.9f, 1.0f)
            : color;
        DrawTexturePro(tex, src, dest, {0, 0}, 0, segmentColor);
    }

    int end = snakeLen - 1;

    // Use head textures during double-headed mode
    int base = GetTime() < wandUntil ? 0 : 10;

    if (snake[end].x - snake[end - 1].x == -1)
        tex = snakeTex[base + 0];

    else if (snake[end].x - snake[end - 1].x == 1)
        tex = snakeTex[base + 1];

    else if (snake[end].y - snake[end - 1].y == -1)
        tex = snakeTex[base + 2];

    else
        tex = snakeTex[base + 3];

    dest = {startX + snake[end].y * pixelSize,
            startY + snake[end].x * pixelSize,
            (float)pixelSize,
            (float)pixelSize};
    // Code by AI: Keep active effects visible, including during double-headed mode.
    segmentColor = rainbowActive
        ? ColorFromHSV((float)(GetTime() * 90.0 +
                      end * 360.0 / snakeLen), 0.9f, 1.0f)
        : (base == 0 && !overclockActive ? SKYBLUE : color);
    DrawTexturePro(tex, src, dest, {0, 0}, 0,
                   segmentColor);

    // Code by AI: Overlay neon traces and circuit nodes on each overclocked segment.
    if (overclockActive) {
        Color neonGreen = {57, 255, 20, 255};
        for (int i = 0; i < snakeLen; i++) {
            float x = startX + snake[i].y * pixelSize;
            float y = startY + snake[i].x * pixelSize;
            float midX = x + pixelSize * 0.55f;
            float midY = y + pixelSize * 0.5f;
            DrawLineEx({x + 4, midY}, {midX, midY}, 2, neonGreen);
            DrawLineEx({midX, midY}, {midX, y + 5}, 2, neonGreen);
            DrawLineEx({midX, y + 5}, {x + pixelSize - 5, y + 5},
                       2, neonGreen);
            DrawCircleV({midX, midY}, 2.5f, neonGreen);
        }
    }
}


void foodRand(mapObj *map, int mapRow, int mapCol, Food &food) {
    int x = -1, y = -1;
    int chance = rand() % 10;
    do {
        x = rand() % mapRow;
        y = rand() % mapCol;
    } while (map[x * mapCol + y] != mapObj::EMPTY);
    
    // Spawn Mystery Box 20%, Magic Wand 10%, GPU Chip 10%,
    // Diamond 10%, Grape 10%, Rainbow 10% and Apple 30%
    if (chance < 2) food = {x, y, Kind::MYSTERY};
    else if (chance == 2) food = {x, y, Kind::WAND};
    else if (chance == 3) food = {x, y, Kind::GPU};
    else if (chance == 4) food = {x, y, Kind::DIAMOND};
    else if (chance == 5) food = {x, y, Kind::GRAPE};
    else if (chance == 6) food = {x, y, Kind::RAINBOW};
    else food = {x, y, Kind::APPLE};

    // 75% of blocking if the food is not at the edge of the map or beside a wall
    bool block = false;
    if ((0 < x && x < mapRow - 1 && 0 < y && y < mapCol - 1) && (rand() % 100 < 75)) {
        block = true;
        const int rowOffsets[] = {-1, 1, 0, 0};
        const int colOffsets[] = {0, 0, -1, 1};
        for (int dir = 0 ; dir < 4 ; dir ++) {
            int nxt_x = x + rowOffsets[dir], nxt_y = y + colOffsets[dir];
            if (map[nxt_x * mapCol + nxt_y] == mapObj::WALL) {
                block = false;
                break;
            }
        }
    }

    if (block) food.blocking = rand() % 14 + 1;
    else food.blocking = 0;

    map[food.x * mapCol + food.y] = mapObj::FOOD;
}

// Code by GitHub Copilot (GPT6-Luna)
bool check(mapObj *map, int mapRow, int mapCol,
           SnakeSeg *walls, int wallCnt) {
    if (map == nullptr || walls == nullptr || mapRow <= 0 ||
        mapCol <= 0 || wallCnt <= 0)
        return false;

    int cellCount = mapRow * mapCol;
    vector<bool> blocked(cellCount, false);
    for (int i = 0; i < cellCount; i++)
        blocked[i] = map[i] == mapObj::WALL;

    for (int i = 0; i < wallCnt; i++) {
        if (walls[i].x < 0 || walls[i].x >= mapRow ||
            walls[i].y < 0 || walls[i].y >= mapCol)
            return false;

        int pos = walls[i].x * mapCol + walls[i].y;
        if (map[pos] != mapObj::EMPTY)
            return false;
        blocked[pos] = true;
    }

    int startRow = mapRow / 2;
    int startCol = mapCol / 2;
    int start = startRow * mapCol + startCol;
    if (blocked[start])
        return false;

    bool hasInitialMove = false;
    const int initialRowOffsets[] = {0, -1, 1};
    const int initialColOffsets[] = {1, 0, 0};
    for (int direction = 0; direction < 3; direction++) {
        int nextRow = startRow + initialRowOffsets[direction];
        int nextColumn = startCol + initialColOffsets[direction];
        if (nextRow >= 0 && nextRow < mapRow &&
            nextColumn >= 0 && nextColumn < mapCol) {
            int next = nextRow * mapCol + nextColumn;
            if (!blocked[next] && map[next] != mapObj::SNAKE)
                hasInitialMove = true;
        }
    }
    if (!hasInitialMove)
        return false;

    vector<bool> visited(cellCount, false);
    vector<int> pending;
    pending.push_back(start);
    visited[start] = true;
    int reachableCount = 0;
    for (size_t i = 0; i < pending.size(); i++) {
        int pos = pending[i];
        int row = pos / mapCol;
        int col = pos % mapCol;
        reachableCount++;

        const int rowOffsets[] = {-1, 1, 0, 0};
        const int colOffsets[] = {0, 0, -1, 1};
        for (int direction = 0; direction < 4; direction++) {
            int nextRow = row + rowOffsets[direction];
            int nextColumn = col + colOffsets[direction];
            if (nextRow < 0 || nextRow >= mapRow ||
                nextColumn < 0 || nextColumn >= mapCol)
                continue;

            int next = nextRow * mapCol + nextColumn;
            if (!blocked[next] && !visited[next]) {
                visited[next] = true;
                pending.push_back(next);
            }
        }
    }

    int availableCount = 0;
    for (int i = 0; i < cellCount; i++)
        if (!blocked[i])
            availableCount++;

    return reachableCount == availableCount;
}

void mazeGen(mapObj *map, int mapRow, int mapCol) {
    int wallCnt;
    if (mapRow <= 10 && mapCol <= 10) {
        wallCnt = rand()%3 + 1; // 1~3
    } else {
        wallCnt = rand()%11 + 5; // 5~15
    }

    SnakeSeg *walls = new SnakeSeg[wallCnt];

    bool valid = 0;
    while (!valid) {
        for (int i = 0 ; i < wallCnt ; i ++) {
            int x, y;
            do {
                x = rand()%mapRow;
                y = rand()%mapCol;
            } while (map[x * mapCol + y] != mapObj::EMPTY);
            walls[i] = {x, y};
        }
        valid = check(map, mapRow, mapCol, walls, wallCnt);
    }
    for (int i = 0 ; i < wallCnt ; i ++) {
        map[walls[i].x * mapCol + walls[i].y] = mapObj::WALL;
    }
    delete[] walls;
}

// Booster system variables
double speedUntil = 0;
int extraLives = 0;
// Respawn protection timer
double protectUntil = 0;
bool waitingTurn = false;
Dir crashDir = Dir::RIGHT;
// Booster notification
const char *boosterMsg = "";
double msgUntil = 0;

// Code by AI: Handle temporary food effects and overclock score multipliers locally.
void eatFood(mapObj *map, int mapRow, int mapCol, Food &food,
    SnakeSeg *snake, int &snakeLen, int &score, ColorMode &colorMode,
    double &overclockUntil, double &rainbowUntil, Sound foodSound[7]) {

    food.blocking = 0;

    // Code by AI: Track this food's score so overclock can double its award.
    int scoreBeforeFood = score;
    bool wasOverclocked = GetTime() < overclockUntil;
    PlaySound(foodSound[static_cast<int>(food.kind)]);
    switch (food.kind) {
        case Kind::APPLE:
            score += 10;
            break;
        
        // Activate double-headed snake mode
        case Kind::WAND:
            score += 50;
            wandUntil = GetTime() + 10;

            boosterMsg = "Double Head! Press E (10s)";
            msgUntil = GetTime() + 2;

            break; 

        case Kind::MYSTERY: {
            score += 30; 
            
            // Randomly select one of three boosters
            Booster b = static_cast<Booster>(rand() % 3);
            // Display notification for 1.5 seconds
            msgUntil = GetTime() + 1.5;

            switch (b) {

                case Booster::SPEED:
                    speedUntil = GetTime() + 5;
                    boosterMsg = "Speed up! (5s)";
                    break;

                case Booster::SIZE_REDUCER:
                    boosterMsg = "Size reduced!";

                    for (int i = 0; i < 3 && snakeLen > 2; i++) {
                        snakeLen--;

                        SnakeSeg tail = snake[snakeLen];

                        map[tail.x * mapCol + tail.y] = mapObj::EMPTY;
                    }
                    break;

                case Booster::EXTRA_LIFE:

                    // Limit total lives to three
                    if (extraLives < 2) {
                        extraLives++;
                        boosterMsg = "Extra life +1!";
                    }
                    else {
                        boosterMsg = "Max lives!";
                    }

                    break;
            }
            break;
        }
        case Kind::GRAPE:
            score += 20;
            colorMode = ColorMode::GRAPE;
            break;
        case Kind::DIAMOND:
            score += 100;
            break;
        case Kind::GPU:
            // Code by AI: Activate or refresh the eight-second overclock mode.
            score += 50;
            overclockUntil = GetTime() + 8;
            boosterMsg = "Overclock! (8s)";
            msgUntil = GetTime() + 2;
            break;
        case Kind::RAINBOW:
            // Code by AI: Activate or refresh the ten-second rainbow mode.
            score += 30;
            rainbowUntil = GetTime() + 10;
            boosterMsg = "Rainbow Mode! (10s)";
            msgUntil = GetTime() + 2;
            break;
        default:
            break;

    }

    // Code by AI: Double points if overclock was already active
    if (wasOverclocked)
        score = scoreBeforeFood + (score - scoreBeforeFood) * 2;

    // Generate new food if the map is not full
    if (snakeLen < mapRow * mapCol)
        foodRand(map, mapRow, mapCol, food);
}

bool insideMap(SnakeSeg head, int mapRow, int mapCol) {
    return (0 <= head.x && head.x < mapRow && 0 <= head.y && head.y < mapCol);
}

bool hit(SnakeSeg head, mapObj *map, int mapCol) {
    return map[head.x * mapCol + head.y] == mapObj::WALL || map[head.x * mapCol + head.y] == mapObj::SNAKE;
}

bool blockedSide(SnakeSeg cell, SnakeSeg neck,
                 mapObj *map, int mapCol) {

    if (cell.x == neck.x && cell.y == neck.y)
        return false;

    return hit(cell, map, mapCol);
}

// Allow food to escape when the snake approaches
void fleeFood(Food &food, SnakeSeg head,
              mapObj *map, int rows, int cols) {

    // Limit each food to two escapes
    if (food.escapes >= 2) return;

    // Wait before escaping again
    if (food.waitSteps > 0) {
        food.waitSteps--;
        return;
    }

    int a = food.x - head.x;
    int b = food.y - head.y;

    // Only escape when the snake is nearby
    if (max(abs(a), abs(b)) > 2) return;

    SnakeSeg choices[8];
    int count = 0;

    // Check all eight directions
    for (int dx = -1; dx <= 1; dx++) {
        for (int dy = -1; dy <= 1; dy++) {

            if (dx == 0 && dy == 0) continue;

            SnakeSeg next = {
                food.x + dx,
                food.y + dy
            };

            if (!insideMap(next, rows, cols))
                continue;

            if (map[next.x * cols + next.y] != mapObj::EMPTY)
                continue;

            // Prevent diagonal movement through obstacles
            if (dx != 0 && dy != 0) {
                if (map[(food.x + dx) * cols + food.y] != mapObj::EMPTY ||
                    map[food.x * cols + food.y + dy] != mapObj::EMPTY)
                    continue;
            }

            int u = a + dx;
            int v = b + dy;

            // Only move farther away from the snake
            if (u*u + v*v <= a*a + b*b)
                continue;

            choices[count++] = next;
        }
    }

    if (count == 0) return;

    // Randomly select an escape direction
    SnakeSeg target = choices[rand() % count];

    map[food.x * cols + food.y] = mapObj::EMPTY;

    food.x = target.x;
    food.y = target.y;

    // Remove barriers when reaching the map boundary
    if (food.x == 0 || food.x == rows - 1 ||
        food.y == 0 || food.y == cols - 1)
            food.blocking = 0;
        
    const int rowOffsets[] = {-1, 1, 0, 0};
    const int colOffsets[] = {0, 0, -1, 1};
    for (int i = 0 ; i < 4 ; i ++) {
        if (map[(food.x + rowOffsets[i]) * cols + (food.y + colOffsets[i])] == mapObj::WALL)
            food.blocking = 0;
            break;
    }

    map[food.x * cols + food.y] = mapObj::FOOD;

    food.escapes++;
    food.waitSteps = 2;
}

// Check whether the tongue can reach the food
bool tongueCanReach(SnakeSeg head, const Food &food,
                    const mapObj *map, int rows, int cols) {

    SnakeSeg target = {food.x, food.y};

    if (!insideMap(head, rows, cols) ||
        !insideMap(target, rows, cols))
        return false;

    // Calculate distance
    int dr = food.x - head.x;
    int dc = food.y - head.y;

    int nr = abs(dr);
    int nc = abs(dc);

    // Check grabbing range
    if (max(nr, nc) > tongueRange || nr + nc == 0)
        return false;

    int sr = (dr > 0) - (dr < 0);
    int sc = (dc > 0) - (dc < 0);

    int r = head.x;
    int c = head.y;

    int ir = 0;
    int ic = 0;

    // Check every cell along the tongue's path
    while (ir < nr || ic < nc) {

        int rowTime = (2 * ir + 1) * nc;
        int colTime = (2 * ic + 1) * nr;

        bool crossRow = rowTime <= colTime;
        bool crossCol = colTime <= rowTime;

        // Prevent grabbing through corners
        if (crossRow && crossCol &&
            (map[(r + sr) * cols + c] != mapObj::EMPTY ||
             map[r * cols + c + sc] != mapObj::EMPTY))
            return false;

        if (crossRow) {
            r += sr;
            ir++;
        }

        if (crossCol) {
            c += sc;
            ic++;
        }

        // Check food barriers
        if (r == food.x && c == food.y) {

            int entry = 0;

            if (crossRow)
                entry |= int(sr > 0 ? Dir::UP : Dir::DOWN);

            if (crossCol)
                entry |= int(sc > 0 ? Dir::LEFT : Dir::RIGHT);

            return map[r * cols + c] == mapObj::FOOD &&
                   !(food.blocking & entry);
        }

        if (map[r * cols + c] != mapObj::EMPTY)
            return false;
    }

    return false;
}

// Shoot the tongue toward nearby food
void shootTongue(SnakeSeg head, Dir dir,
                 const Food &food, mapObj *map,
                 int rows, int cols) {

    tongueUntil = GetTime() + tongueDuration;

    tongueLocked = tongueCanReach(
        head, food, map, rows, cols
    );

    // Automatically target food
    if (tongueLocked) {

        tongueTip = {food.x, food.y};

        return;
    }

    // Extend forward when no food is reachable
    int dr = (dir == Dir::DOWN) - (dir == Dir::UP);
    int dc = (dir == Dir::RIGHT) - (dir == Dir::LEFT);

    tongueTip = head;

    for (int i = 1; i <= tongueRange; i++) {

        SnakeSeg p = {
            head.x + i * dr,
            head.y + i * dc
        };

        if (!insideMap(p, rows, cols) ||
            map[p.x * cols + p.y] != mapObj::EMPTY)
            break;

        tongueTip = p;
    }
}

// Code by AI: Carry local temporary-effect timers into food collection.
bool moveSnake(SnakeSeg *snake, int &snakeLen, mapObj *map,
    int mapRow, int mapCol, Dir dir, Food &food,
    int &score, ColorMode &colorMode, double &overclockUntil,
    double &rainbowUntil, Sound foodSound[7], Level level) {

    SnakeSeg newHead;
    switch (dir) {
        case Dir::UP:
            newHead = {snake[0].x - 1, snake[0].y};
            break;
        case Dir::DOWN:
            newHead = {snake[0].x + 1, snake[0].y};
            break;
        case Dir::LEFT:
            newHead = {snake[0].x, snake[0].y - 1};
            break;
        case Dir::RIGHT:
            newHead = {snake[0].x, snake[0].y + 1};
            break;
    }

    // Code by AI: Allow diagonal movement during GPU overclock.
        int dr = IsKeyDown(KEY_S) - IsKeyDown(KEY_W);
        int dc = IsKeyDown(KEY_D) - IsKeyDown(KEY_A);

        bool diagonal = GetTime() < overclockUntil && dr && dc;

        if (diagonal) {
            newHead = {snake[0].x + dr, snake[0].y + dc};
        }

        // Check the direction of entry
        int entry = 0;

        if (newHead.x < snake[0].x)
            entry |= static_cast<int>(Dir::DOWN);

        if (newHead.x > snake[0].x)
            entry |= static_cast<int>(Dir::UP);

        if (newHead.y < snake[0].y)
            entry |= static_cast<int>(Dir::RIGHT);

        if (newHead.y > snake[0].y)
            entry |= static_cast<int>(Dir::LEFT);

        // Check collision and prevent diagonal corner cutting
        if (!insideMap(newHead, mapRow, mapCol) ||
            hit(newHead, map, mapCol) ||
            (diagonal && (blockedSide({newHead.x, snake[0].y}, snake[1], map, mapCol) || blockedSide({snake[0].x, newHead.y}, snake[1], map, mapCol))) ||
            (newHead.x == food.x && newHead.y == food.y && (food.blocking & entry))) {
        
        tongueLocked = false;
        tongueUntil = 0;
        return false;
    }

    // Collect food grabbed by the tongue
    if (tongueLocked &&
        food.x == tongueTip.x &&
        food.y == tongueTip.y) {

        // Clear the original food position
        map[food.x * mapCol + food.y] = mapObj::EMPTY;

        // Pull food toward the snake
        food.x = newHead.x;
        food.y = newHead.y;

        map[food.x * mapCol + food.y] = mapObj::FOOD;
    }
    // Reset the target
    tongueLocked = false;

    for (int i = snakeLen; i > 0; i--) {
        snake[i] = snake[i - 1];
    }
    snake[0] = newHead;
    if (map[newHead.x * mapCol + newHead.y] != mapObj::FOOD) {
        map[snake[snakeLen].x * mapCol + snake[snakeLen].y] = mapObj::EMPTY;
    }

    map[newHead.x * mapCol + newHead.y] = mapObj::SNAKE;

    if (snake[0].x == food.x && snake[0].y == food.y) {
        snakeLen++;
        eatFood(map, mapRow, mapCol, food, snake, snakeLen, score, colorMode,
                overclockUntil, rainbowUntil, foodSound);
    }
    else {
    // Move food away from the snake in medium and high level
        if (level != Level::EASY) fleeFood(food, snake[0], map, mapRow, mapCol);
    }

    return true;
}

void drawFood(Food food, Texture2D foodTex[7], int mapRow, int mapCol, int pixelSize, float ratio, int screenWidth, int screenHeight) {
    float startX = screenWidth / 2 - pixelSize * mapCol / 2.0 + food.y * pixelSize;
    float startY = screenHeight / 2 - pixelSize * mapRow / 2.0 + food.x * pixelSize;
    Texture2D tex = foodTex[static_cast <int> (food.kind)];
    Rectangle src = {0, 0, (float)tex.width, (float)tex.height},
              dest = {startX, startY, (float)pixelSize, (float)pixelSize};

    DrawTexturePro(tex, src, dest, {0, 0}, 0, WHITE);
    
    float thickness = 4 * ratio;

    if (food.blocking & static_cast<int>(Dir::UP)) {
        DrawLineEx((Vector2){startX - thickness / 2, startY},
                   (Vector2){startX + pixelSize + thickness / 2, startY},
                   thickness, PINK);
    }
    if (food.blocking & static_cast<int>(Dir::DOWN)) {
        DrawLineEx((Vector2){startX - thickness / 2, startY + pixelSize},
                   (Vector2){startX + pixelSize + thickness / 2, startY + pixelSize},
                   thickness, PINK);
    }
    if (food.blocking & static_cast<int>(Dir::LEFT)) {
        DrawLineEx((Vector2){startX, startY - thickness / 2},
                   (Vector2){startX, startY + pixelSize + thickness / 2},
                   thickness, PINK);
    }
    if (food.blocking & static_cast<int>(Dir::RIGHT)) {
        DrawLineEx((Vector2){startX + pixelSize, startY - thickness / 2},
                   (Vector2){startX + pixelSize, startY + pixelSize + thickness / 2},
                   thickness, PINK);
    }
}


// Respawn the snake in a safe position
bool respawn(SnakeSeg *snake, int &len,
             mapObj *map, int rows, int cols, Dir &dir) {

    // Search for a safe row starting from the center
    for (int i = 0; i < rows; i++) {

        int r = (rows / 2 + i) % rows;
        int c = cols / 2;
        int pos = r * cols + c;

        bool safe = true;

        // Check the snake's body and the next position
        for (int j = -2; j <= 1; j++) {

            mapObj cell = map[pos + j];

            if (cell != mapObj::EMPTY &&
                cell != mapObj::SNAKE) {
                safe = false;
            }
        }

        if (!safe) continue;

        // Remove the original snake
        for (int j = 0; j < len; j++) {
            map[snake[j].x * cols + snake[j].y] = mapObj::EMPTY;
        }

        // Reset snake length and direction
        len = 3;
        dir = Dir::RIGHT;

        // Create the new snake
        for (int j = 0; j < len; j++) {

            snake[j] = {r, c - j};

            map[pos - j] = mapObj::SNAKE;
        }

        return true;
    }

    return false;
}

#include "statusBar.hpp"
#include "tutorial.hpp"
int main() {
    const int screenWidth = 800;
    const int screenHeight = 450;
    const int minRow = 5, maxRow = 18, minCol = 5, maxCol = 32;
    int pixelSize = 25;
    int mapRow, mapCol, snakeLen = 3;
    Dir snakeDir = Dir::RIGHT;
    bool turnQueued = false;
    int snakeSpeed = 4, speedFrameCnt = -1, score = 0;
    // Code by AI: Keep rainbow timing and particles local to this game session.
    double overclockUntil = 0;
    double rainbowUntil = 0;
    RainbowParticle rainbowParticles[64] = {};
    int nextRainbowParticle = 0;
    mapObj *map = nullptr;
    SnakeSeg *snake = nullptr;
    Food food;
    ColorMode colorMode = ColorMode::NORMAL;
    Level level = Level::EASY;

    Status status = Status::START;
    Button startBtn("resources/startButton.png");
    Button howToPlayBtn("resources/howToPlay.png");
    Button exitBtn("resources/exit.png");
    Button doneBtn("resources/done.png");
    Button restartBtn("resources/restart.png");
    Button mainBtn("resources/mainMenu.png");
    TextBox rowBox(375, 90, 2, true);
    TextBox colBox(350, 35, 2, true);
    RadioButton radioButton(150, 250, 3);

    SetConfigFlags(FLAG_WINDOW_HIGHDPI);
    InitWindow(screenWidth, screenHeight, "Snake Game");
    // Also support launching the game from a different working directory.
    if (!FileExists("resources/startButton.png")) {
        ChangeDirectory(GetApplicationDirectory());
    }
    InitAudioDevice();
    SetTargetFPS(60);

    char snakeImgFiles[14][21] = {"resources/headU.png", "resources/headD.png",
                                  "resources/headL.png", "resources/headR.png",
                                  "resources/bodyH.png", "resources/bodyV.png",
                                  "resources/bodyLU.png", "resources/bodyRU.png",
                                  "resources/bodyLD.png", "resources/bodyRD.png",
                                  "resources/tailU.png", "resources/tailD.png",
                                  "resources/tailL.png", "resources/tailR.png",
    };

    Texture2D snakeTex[14], foodTex[7];
    Image image;
    for (int i = 0; i < 14; i++) {
        image = LoadImage(snakeImgFiles[i]);
        snakeTex[i] = LoadTextureFromImage(image);
        UnloadImage(image);
    }

    char foodImgFiles[7][22] = {"resources/apple.png", "resources/grape.png",
                                "resources/rainbow.png", "resources/mystery.png",
                                "resources/GPU.png", "resources/wand.png",
                                "resources/diamond.png"};
                  
    for (int i = 0 ; i < 7 ; i ++) {
        image = LoadImage(foodImgFiles[i]);
        foodTex[i] = LoadTextureFromImage(image);
        UnloadImage(image);
    }

    const char *soundFiles[7] = {"resources/apple.mp3", "resources/grape.mp3",
                                 "resources/rainbow.mp3", "resources/mystery.mp3",
                                 "resources/GPU.mp3", "resources/wand.mp3",
                                 "resources/diamond.mp3"};

    Sound foodSound[7];
    for (int i = 0 ; i < 7 ; i ++) foodSound[i] = LoadSound(soundFiles[i]);

    startBtn.init(screenWidth / 2 - 150, screenHeight / 2 - 200);
    howToPlayBtn.init(screenWidth / 2 - 150, screenHeight / 2 - 50);
    exitBtn.init(screenWidth / 2 - 150, screenHeight / 2 + 100);
    doneBtn.init(screenWidth - 350, screenHeight - 150);
    restartBtn.init(screenWidth / 2 - 150, screenHeight / 2 - 200);
    mainBtn.init(screenWidth / 2 - 150, screenHeight / 2 - 50);

    const char *options[3] = {"Easy", "Medium", "High"};
    radioButton.init(options);
    srand((unsigned int)time(NULL));
    Tutorial lesson;
    RenderTexture2D canvas=LoadRenderTexture(800,450);
    SetTextureFilter(canvas.texture,TEXTURE_FILTER_POINT);
    SetExitKey(KEY_NULL);

    while (!WindowShouldClose() && status != Status::QUIT) {
        if (IsKeyPressed(KEY_F11)) {
            ToggleBorderlessWindowed();
        }

        int sw = GetScreenWidth(), sh = GetScreenHeight();
        float ratio = sw * 1.0 / screenWidth;
        // Reserve space for the status bar
        float k = min(sw / 800.0f, sh / 450.0f);
        int barH = int(80 * k);
        int boardH = sh + barH;

        pixelSize = max(1, min((sw - 6) / maxCol,
                            (sh - barH - 6) / maxRow));

        if(IsKeyPressed(KEY_ESCAPE)){
            if(status==Status::HOW_TO_PLAY){lesson.clearEffects();status=Status::START;}
            else break;
        }
        switch (status) {
            case Status::HOW_TO_PLAY:
                lesson.update(status,foodSound);
                break;
            case Status::START:
                if (startBtn.handle(ratio)) {
                    status = Status::INPUT_GRID_SIZE;
                }
                if (howToPlayBtn.handle(ratio)) {
                    lesson.reset(0);
                    status = Status::HOW_TO_PLAY;
                }
                if (exitBtn.handle(ratio)) {
                    status = Status::QUIT;
                }
                break;
            case Status::INPUT_GRID_SIZE:
                rowBox.handle(ratio);
                colBox.handle(ratio);
                level = static_cast<Level>(radioButton.handle(ratio));
                if (doneBtn.handle(ratio)) {
                    string rowStr = rowBox.getVal(), colStr = colBox.getVal();
                    if (rowStr == "") mapRow = minRow;
                    else mapRow = max(minRow, min(maxRow, stoi(rowStr)));
                    if (colStr == "") mapCol = minCol;
                    else mapCol = max(minCol, min(maxCol, stoi(colStr)));
                    map = new mapObj[mapRow * mapCol]{mapObj::EMPTY};
                    snake = new SnakeSeg[mapRow * mapCol]
                    {{mapRow / 2, mapCol / 2},
                     {mapRow / 2, mapCol / 2 - 1},
                     {mapRow / 2, mapCol / 2 - 2}};

                    map[(mapRow / 2) * mapCol + (mapCol / 2)] = mapObj::SNAKE;
                    map[(mapRow / 2) * mapCol + (mapCol / 2 - 1)] = mapObj::SNAKE;
                    map[(mapRow / 2) * mapCol + (mapCol / 2 - 2)] = mapObj::SNAKE;

                    snakeLen = 3;
                    snakeDir = Dir::RIGHT;
                    turnQueued = false;
                    snakeSpeed = 4;
                    speedFrameCnt = 0;
                    score = 0;

                    // Reset booster effects
                    tongueLocked = false;
                    tongueUntil = 0;
                    speedUntil = 0;
                    wandUntil = 0;
                    overclockUntil = 0;
                    // Code by AI: Reset rainbow effects when starting a new game.
                    rainbowUntil = 0;
                    nextRainbowParticle = 0;
                    for (int i = 0; i < 64; i++)
                        rainbowParticles[i].expiresAt = 0;
                    protectUntil = 0;
                    extraLives = 0;
                    waitingTurn = false;
                    msgUntil = 0;

                    if (level == Level::HIGH) mazeGen(map, mapRow, mapCol);
                    foodRand(map, mapRow, mapCol, food);
                    colorMode = ColorMode::NORMAL;
                    status = Status::RUNNING;
                }
                break;
            case Status::RUNNING:

                // Code by AI: Advance live rainbow particles independently of snake ticks.
                for (int i = 0; i < 64; i++) {
                    if (GetTime() < rainbowParticles[i].expiresAt) {
                        float delta = GetFrameTime();
                        rainbowParticles[i].x += rainbowParticles[i].vx * delta;
                        rainbowParticles[i].y += rainbowParticles[i].vy * delta;
                        rainbowParticles[i].vy += 24.0f * delta;
                    }
                }

                // Switch the controlled head during double-headed mode
                if (GetTime() < wandUntil && IsKeyPressed(KEY_E)) {

                    reverseSnake(snake, snakeLen, snakeDir);

                    tongueLocked = false;
                    tongueUntil = 0;

                    waitingTurn = false;
                    speedFrameCnt = 0;

                    break;
                }

                // Resume movement after changing direction
                if (waitingTurn && snakeDir != crashDir)
                    waitingTurn = false;

                // Activate or deactivate the speed booster
                // Code by AI: Either boost grants +50%; their speed bonuses do not stack.
                snakeSpeed = (GetTime() < speedUntil ||
                              GetTime() < overclockUntil) ? 6 : 4;

                // Activate tongue grab during overclock mode
                if (GetTime() < overclockUntil &&
                    !waitingTurn &&
                    IsKeyPressed(KEY_F)) {

                    shootTongue(snake[0], snakeDir, food,
                                map, mapRow, mapCol);
                }

                // Update snake movement
                if (!waitingTurn && ++speedFrameCnt >= 60 / snakeSpeed) {

                    speedFrameCnt = 0;
                    turnQueued = false;

                    // Code by AI: Pass both temporary-effect timers into food collection.
                    if (!moveSnake(snake, snakeLen, map,
                        mapRow, mapCol, snakeDir, food, score, colorMode,
                        overclockUntil, rainbowUntil, foodSound, level)) {

                        // Handle collision during protection
                        if (GetTime() < protectUntil) {

                            waitingTurn = true;
                            crashDir = snakeDir;
                        }

                        // Consume an extra life and respawn
                        else if (extraLives > 0) {

                            extraLives--;

                            waitingTurn = !respawn(snake, snakeLen, map,
                                                mapRow, mapCol, snakeDir);

                            crashDir = snakeDir;

                            // Activate protection for three seconds
                            protectUntil = GetTime() + 3;

                            // Clear temporary booster effects
                            tongueLocked = false;
                            tongueUntil = 0;
                            speedUntil = 0;
                            wandUntil = 0;
                            overclockUntil = 0;
                            // Code by AI: End rainbow mode with the other temporary effects.
                            rainbowUntil = 0;

                            boosterMsg = "Protected! (3s)";
                            msgUntil = protectUntil;
                        }

                        // No lives remaining
                        else {
                            status = Status::GAME_OVER;
                        }
                    } else {
                        // Code by AI: Emit colored particles behind every rainbow-mode movement.
                        if (GetTime() < rainbowUntil) {
                            float mapStartX = sw / 2.0f - pixelSize * mapCol / 2.0f;
                            float mapStartY = boardH / 2.0f - pixelSize * mapRow / 2.0f;
                            SnakeSeg tail = snake[snakeLen - 1];
                            for (int i = 0; i < 3; i++) {
                                RainbowParticle &particle =
                                    rainbowParticles[nextRainbowParticle];
                                nextRainbowParticle =
                                    (nextRainbowParticle + 1) % 64;
                                particle.x = mapStartX + (tail.y + 0.5f) * pixelSize;
                                particle.y = mapStartY + (tail.x + 0.5f) * pixelSize;
                                particle.vx = (rand() % 161 - 80) * ratio;
                                particle.vy = (rand() % 161 - 80) * ratio - 25.0f * ratio;
                                particle.expiresAt = GetTime() + 0.65;
                                particle.color = ColorFromHSV(
                                    (float)(rand() % 360), 0.9f, 1.0f);
                            }
                        }
                        if (snakeLen == mapRow * mapCol)
                            status = Status::GAME_OVER;
                    }
                }

                // Code by GitHub Copilot (GPT-6 Luna): Fix the bug where quickly pressing two keys to turn back causes game over
                if (!turnQueued) {
                    if (IsKeyPressed(KEY_W) && snakeDir != Dir::DOWN) {
                        snakeDir = Dir::UP;
                        turnQueued = true;
                    } else if (IsKeyPressed(KEY_A) && snakeDir != Dir::RIGHT) {
                        snakeDir = Dir::LEFT;
                        turnQueued = true;
                    } else if (IsKeyPressed(KEY_S) && snakeDir != Dir::UP) {
                        snakeDir = Dir::DOWN;
                        turnQueued = true;
                    } else if (IsKeyPressed(KEY_D) && snakeDir != Dir::LEFT) {
                        snakeDir = Dir::RIGHT;
                        turnQueued = true;
                    }
                }
                break;
            case Status::GAME_OVER:
                if (map != nullptr) delete[] map;
                map = nullptr;
                if (snake != nullptr) delete[] snake;
                snake = nullptr;
                if (restartBtn.handle(ratio)) {
                    status = Status::INPUT_GRID_SIZE;
                }
                if (mainBtn.handle(ratio)) {
                    status = Status::START;
                }
                if (exitBtn.handle(ratio)) {
                    status = Status::QUIT;
                }

                break;
            default:
                break;
        }

        if(status==Status::HOW_TO_PLAY){
            BeginTextureMode(canvas);
            lesson.draw(snakeTex,foodTex);
            EndTextureMode();
        }
        BeginDrawing();
        ClearBackground(WHITE);
        switch (status) {
            case Status::HOW_TO_PLAY:
                ClearBackground(lesson.bg);
                DrawTexturePro(canvas.texture,{0,0,800,-450},
                    {(sw-800*k)/2,(sh-450*k)/2,800*k,450*k},{0,0},0,WHITE);
                break;
            case Status::START:
                startBtn.render(ratio);
                howToPlayBtn.render(ratio);
                exitBtn.render(ratio);
                break;
            case Status::INPUT_GRID_SIZE:
                DrawText("Input map width: ", 50 * ratio, 50 * ratio, 30 * ratio, BLACK);
                DrawText("Input map height: ", 50 * ratio, 100 * ratio, 30 * ratio, BLACK);
                DrawText("Width: 5 ~ 32, height: 5 ~ 18", 50 * ratio, 150 * ratio, 30 * ratio, BLACK);
                DrawText("Automatically constrained on clicking Done", 50 * ratio, 200 * ratio, 20 * ratio, BLACK);
                DrawText("Level: ", 50 * ratio, 250 * ratio, 30 * ratio, BLACK);
                rowBox.render(ratio);
                colBox.render(ratio);
                radioButton.render(ratio);
                doneBtn.render(ratio);
                break;
            case Status::RUNNING: {

                drawMap(map, mapRow, mapCol, pixelSize, sw, boardH);
                // Blink during respawn protection
                if (GetTime() >= protectUntil ||
                    int(GetTime() * 8) % 2 == 0) {

                    // Code by AI: Show temporary visuals only while their timers are active.
                    drawSnake(snake, snakeLen, snakeTex,
                            mapRow, mapCol, pixelSize, sw, boardH, colorMode,
                            GetTime() < overclockUntil,
                            GetTime() < rainbowUntil);
                }
                // Code by AI: Fade out the rainbow particles as they travel away from the snake.
                for (int i = 0; i < 64; i++) {
                    double remaining = rainbowParticles[i].expiresAt - GetTime();
                    if (remaining > 0) {
                        Color particleColor = rainbowParticles[i].color;
                        particleColor.a = (unsigned char)(255 * remaining / 0.65);
                        DrawCircleV({rainbowParticles[i].x, rainbowParticles[i].y},
                                    3.5f * ratio, particleColor);
                    }
                }
                drawFood(food, foodTex, mapRow, mapCol, pixelSize, ratio, sw, boardH);

                // Draw the snake's tongue
                if (GetTime() < tongueUntil) {

                    float x = sw / 2 - pixelSize * mapCol / 2.0f
                            + pixelSize / 2.0f;

                    float y = boardH / 2 - pixelSize * mapRow / 2.0f
                            + pixelSize / 2.0f;

                    // Snake head position
                    Vector2 a = {
                        x + snake[0].y * pixelSize,
                        y + snake[0].x * pixelSize
                    };

                    // Calculate tongue animation progress
                    double t = (tongueUntil - GetTime()) / tongueDuration;

                    // Extend and retract the tongue
                    float extend = float(4 * t * (1 - t));

                    // Calculate animated tongue tip position
                    Vector2 b = {
                        a.x + (tongueTip.y - snake[0].y)
                            * pixelSize * extend,

                        a.y + (tongueTip.x - snake[0].x)
                            * pixelSize * extend
                    };

                    // Adjust the forked tongue size
                    float dist = max(abs(b.x - a.x),
                                    abs(b.y - a.y));

                    float scale = min(0.3f,
                                    0.22f * pixelSize / max(1.0f, dist));

                    float u = (b.x - a.x) * scale;
                    float v = (b.y - a.y) * scale;

                    Vector2 fork = {b.x - u, b.y - v};

                    // Draw tongue and two tips
                    DrawLineEx(a, fork, 3 * ratio, MAROON);

                    DrawLineEx(fork, {b.x - v, b.y + u},
                            2 * ratio, RED);

                    DrawLineEx(fork, {b.x + v, b.y - u},
                            2 * ratio, RED);
                }
                
                drawStatusBar(sw, barH, k, score, snakeLen, snakeSpeed, overclockUntil, rainbowUntil);

                drawBoosterHint(sw, sh, barH, k,
                                pixelSize, mapRow, mapCol,
                                snake, snakeLen, food);
                break;
            }
            
            case Status::GAME_OVER:
                DrawText("Game over!", 8 * ratio, 8 * ratio, 24 * ratio, BLACK);
                DrawText(TextFormat("score: %d", score), 8 * ratio, 35 * ratio, 20 * ratio, BLACK);
                restartBtn.render(ratio);
                mainBtn.render(ratio);
                exitBtn.render(ratio);
                break;
            default:
                break;
        }
        EndDrawing();
    }
    UnloadRenderTexture(canvas);

    startBtn.unloadTex();
    howToPlayBtn.unloadTex();
    exitBtn.unloadTex();
    doneBtn.unloadTex();
    restartBtn.unloadTex();
    mainBtn.unloadTex();
    radioButton.freeMem();
    for (int i = 0; i < 14; i++) UnloadTexture(snakeTex[i]);
    for (int i = 0; i < 7; i++) {
        UnloadTexture(foodTex[i]);
        UnloadSound(foodSound[i]);
    }
    
    if (map != nullptr) delete[] map;
    if (snake != nullptr) delete[] snake;
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
