#define ENUMS_HPP 1

enum class Dir : int {
    UP = 1,
    DOWN = 2,
    LEFT = 4,
    RIGHT = 8
};

constexpr int operator|(Dir d1, Dir d2) {
    return ((int)d1) | ((int)d2);
}

enum class Kind : int {
    // Type          Chance
    APPLE,        // 30%
    GRAPE,        // 10%
    RAINBOW,      // 10%
    MYSTERY,      // 20%
    GPU,          // 10%
    WAND,         // 10%
    DIAMOND       // 10%
};

// Define the three possible boosters obtained from a Mystery Box.
enum class Booster : int {
    SPEED,
    SIZE_REDUCER,
    EXTRA_LIFE
};

enum class Status : int {
    START,
    INPUT_GRID_SIZE,
    RUNNING,
    PAUSED,
    GAME_OVER,
    HOW_TO_PLAY,
    QUIT
};

enum class mapObj : int {
    EMPTY,
    WALL,
    SNAKE,
    FOOD,
};

enum class ColorMode : int {
    NORMAL,
    GRAPE,
    RAINBOW,
    OVERCLOCK
};

enum class Level : int {
    EASY,
    MEDIUM,
    HIGH
};
