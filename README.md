# NCKU_115-Program-Design_Final-project (Game title, to be determined)

<!--
Program Design (I) — Final Project (Snake) · NCKU CSIE
HOW TO USE THIS TEMPLATE:
  1. Rename this file to README.md and put it at the root of your GitHub repo.
  2. Replace every <...> placeholder with your own content.
  3. Delete the hint lines in (parentheses) and these comment blocks before you submit.
  4. Everything in this file MUST be written in English.
-->

A short one-line tagline for your game. <e.g., "A neon night-market Snake with three boosters and a level mode.">

## Team

(1–3 members. List each member's student ID and the parts they worked on.)

| Student ID | Contribution (parts worked on) |
| --- | --- |
| F74156097 | Main page; Map size input; Snake image; w/a/s/d control; Collision check; game over page; Rainbow mode; Overclock mode;  |
| <ID number> | Booster system; Double headed mode; Food escaping; Forked tongue fliking; Diagonally moving |

## Links

- **Playable game (itch.io):** <https://your-game.itch.io/...>
- **5-minute code walkthrough video:** <https://... (unlisted YouTube or Google Drive)>
- **1-minute showcase video:** <https://...>

## About the Game

<One short paragraph: what your game is, and what makes it fun or different.>

## How to Build and Run

- **Language:** C++
- **Compiler / tools:** g++ / Raylib
- **Platform tested on:** Windows 11, Ubuntu 26.04

**Build**

Ubuntu:

```bash
g++ snake.cpp -fdiagnostics-color=always -g snake.cpp -o snake -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -lwayland-client"
```

Windows:

```powershell
g++ -fdiagnostics-color=always -g snake.cpp -o snake.exe -lraylib -lm -lopengl32 -lgdi32 -lwinmm
```

**Run**

```bash
./snake    # snake.exe on Windows
```

### Install Raylib on Windows (msys2)

1. Open msys2 ucrt64 terminal
2. Run `pacman -S mingw-w64-ucrt-x86_64-raylib`

### Install Raylib on Ubuntu

1. Install required tools and dependencies:

```bash
sudo apt install build-essential git libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
```

2. Run the commands below:

```bash
git clone https://github.com/raysan5/raylib
cd raylib/src 
make PLATFORM=PLATFORM_DESKTOP_GLFW GLFW_LINUX_ENABLE_WAYLAND=TRUE GLFW_LINUX_ENABLE_X11=FALSE
sudo make install
sudo ldconfig
```

## Controls

- **Move:** W / A / S / D  (up / left / down / right)
- **Switch head direction during double headed mode:** E
- **Flick tongue during overclock mode:** F

## Features

### Basic Part

- **Map system:** <briefly describe it — map size input (min 5), the 2D grid, food & obstacles placed with rand(), and your win/lose conditions.>
- **Booster system:** <describe Speed Booster, Size Reducer, and Extra Life — how they appear and what they do.>

### Extra Part

<List what you added beyond the basic game. For each item, say what it is AND which tools / libraries / techniques you used to build it.>

- <Feature 1 — what it is; tools/techniques used>
- <Feature 2 — what it is; tools/techniques used>

## Tools and Libraries Used

Raylib

## Use of Generative AI  (required)

`textBox.hpp` was written by Claude from [the text input box example](https://www.raylib.com/examples/text/loader.html?name=text_input_box) and modified by swanjeng.

In `snake.cpp`, `directionTo()` and `GetBodyTexture()` were written by Claude and modified by swanjeng.

## Notes

<Anything else you want the TAs to know.>