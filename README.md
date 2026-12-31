# ISOLATION//UNKNOWN

A 3D parkour and stealth escape game built in **pure C++ and OpenGL 3.3 Core Profile** (no ready-made game engines). Navigate 5 sectors of a liminal facility by outrunning the Shadow Wall, evading patrolling AI, collecting key cores, and uncovering data logs.

## Tech Stack
- **Language:** C++
- **Graphics API:** OpenGL 3.3 Core Profile
- **Libraries:** GLFW, GLEW (`opengl32.lib`)
- **IDE:** Visual Studio (x64 Debug)

## How to Build & Run
1. Open the Visual Studio solution (`.sln`).
2. Ensure **GLFW** and **GLEW** include/lib paths are configured for **x64 Debug**.
3. Build and run (`Ctrl + F5`).

## Controls
| Key | Action |
|---|---|
| `W A S D` | Move / Sprint |
| `Mouse` | Look around |
| `SPACE` | Jump / Wall-run / Skip Prologue / Respawn at Checkpoint |
| `CTRL` | Crouch / Slide |
| `E` | Hide in Locker / Exit Locker / Read Data Log |
| `H` | Open How to Play Visual Guide (from Title) |
| `S` | Open Stage Select Menu (from Title / How to Play) |
| `R` | Restart current sector (or Reset Progress in Stage Select) |
| `M` | Return to Main Menu |
| `INSERT` | Toggle Debug Overlay (FPS, Delta Time, Player Position) |
| `1 - 5` | Jump to Sector 1–5 (during gameplay or if unlocked in Stage Select) |
| `ESC` | Quit |

## Project Files
- `GroupAssignment.cpp` — Main game loop, state machine, menus, HUD, checkpoints, debug overlay
- `Shader.h` — Blinn-Phong lighting, triplanar procedural panel/grain textures, distance fog
- `Math3D.h` — Vectors, matrices, perspective/lookAt helpers
- `BoxRenderer.h` — 3D cube rendering utility
- `World.h` — Level geometry & AABB collision
- `Player.h` — Movement, physics, camera (1st/3rd-person POV)
- `Section1.h`, `Section2.h`, `LevelsExtra.h` — Sector layouts, keys, lockers, data logs
- `Enemies.h` — Shadow Wall, Rusher, Sentinel, Stalker AI
- `HUD.h` — 2D rectangles, text rendering, speed lines
