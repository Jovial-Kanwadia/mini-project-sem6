# GameEngine

A custom 2D game engine built with C++ and OpenGL, featuring a complete rendering pipeline, entity system, physics simulation, and cross-platform support. The engine provides a simple yet powerful API for creating 2D games — you subclass the core `PixelGameEngine` class, override a few methods, and you have a fully functional game with pixel-level rendering, input handling, and a game loop.

The included `main.cpp` demonstrates a complete **Asteroids** game built on top of the engine, showcasing entity management, particle effects, collision detection, and state machines.

---

## Project Structure

```
GameEngine/
├── GameEngine.h            # Core engine header (single-header pixel game engine)
├── main.cpp                # Game application (Asteroids) — your game goes here
├── engine/                 # Engine subsystem modules
│   ├── core.cpp            # Core engine systems & game loop
│   ├── core.h              # Core engine header & memory management
│   ├── entity_system.cpp   # Entity component system implementation
│   ├── entity_system.h     # Entity types, flags & collision volumes
│   ├── intrinsics.h        # CPU/math intrinsic wrappers (sqrt, sin, cos, etc.)
│   ├── engine_math.h       # Vector math library (v2, v3, v4, rectangles, lerp)
│   ├── platform.h          # Platform abstraction layer & type definitions
│   ├── random.h            # Precomputed random number tables for fast RNG
│   ├── renderer.cpp        # Software rendering pipeline (bitmap blitting, transforms)
│   ├── renderer.h          # Render groups, bitmaps & draw command structures
│   ├── physics.cpp         # Physics & spatial simulation (region-based)
│   ├── physics.h           # Simulation region, movement specs & spatial hashing
│   ├── world.cpp           # World/chunk management & entity storage
│   ├── world.h             # World chunks, positions & spatial partitioning
│   ├── platform_win32.cpp  # Win32 platform layer (window, input, audio, hot-reload)
│   └── platform_win32.h    # Win32 platform types & structures
├── tools/                  # Build & development tools
│   ├── build.bat           # Windows debug build script
│   ├── build_release.bat   # Windows release/optimized build script
│   ├── asset_downloader.js # Asset pipeline utility
│   ├── engine_config.json  # Engine configuration data
│   ├── profiler.bat        # CPU profiling script (IACA)
│   ├── setup_env.bat       # MSVC development environment setup
│   └── static_analysis.bat # Static analysis for globals & statics
├── profiler/               # Performance analysis tools
│   ├── iaca.exe            # Intel Architecture Code Analyzer
│   └── iacaMarks.h         # IACA instrumentation markers
├── assets/                 # Game assets (sprites, sounds, maps, etc.)
├── Makefile                # Cross-platform build system (Linux/macOS)
└── README.md               # This file
```

---

## Engine Features

| Feature | Description |
|---------|-------------|
| **Pixel Rendering** | Direct pixel manipulation with hardware-accelerated OpenGL display. Draw pixels, lines, circles, triangles, rectangles, and text out of the box. |
| **Sprite & Decal System** | Load PNG images as sprites, render them with transformations, and use GPU-resident decals for high-performance drawing. |
| **Input Handling** | Full keyboard and mouse input with pressed/held/released state tracking per frame. |
| **Entity System** | Flexible entity management with collision volumes, spatial flags, and type-based dispatch. |
| **Physics Simulation** | Region-based spatial simulation with configurable drag, acceleration, and collision response. |
| **Math Library** | Complete 2D/3D/4D vector math, axis-aligned rectangles, barycentric coordinates, lerp, clamping, and safe division. |
| **World Management** | Chunk-based infinite world with spatial hashing and entity block storage. |
| **Software Renderer** | Bitmap rendering pipeline with render groups, coordinate systems, environment mapping, and alpha blending. |
| **Random Number Generation** | Precomputed random tables for deterministic, allocation-free RNG in hot paths. |
| **Cross-Platform** | Runs on Windows (Win32/OpenGL), Linux (X11/OpenGL), and macOS (GLUT/OpenGL). Emscripten (WebAssembly) also supported. |
| **Performance Profiling** | Built-in cycle counters, timed blocks, and IACA integration for micro-optimization. |
| **Hot Reloading** | (Win32) Game logic compiled as a DLL — reloads automatically while the engine is running. |

---

## Creating Your Own Game

The engine uses a simple inheritance pattern. You create a class that extends `olc::PixelGameEngine`, override two methods, and call `Construct()` + `Start()` in `main()`.

### Minimal Example

Create a new file (or modify `main.cpp`):

```cpp
#define OLC_PGE_APPLICATION
#include "GameEngine.h"

class MyGame : public olc::PixelGameEngine
{
public:
    MyGame()
    {
        sAppName = "My Game";
    }

    // Called once at startup — load assets, initialize state
    bool OnUserCreate() override
    {
        return true;
    }

    // Called every frame — update logic and draw
    bool OnUserUpdate(float fElapsedTime) override
    {
        // Clear screen
        Clear(olc::BLACK);

        // Draw a moving circle
        static float x = 100.0f;
        x += 50.0f * fElapsedTime;
        if (x > ScreenWidth()) x = 0;

        FillCircle(int(x), ScreenHeight() / 2, 10, olc::CYAN);
        DrawString(10, 10, "Hello GameEngine!", olc::WHITE, 2);

        return true; // return false to exit
    }
};

int main()
{
    MyGame game;
    if (game.Construct(640, 480, 2, 2))  // width, height, pixel_w, pixel_h
        game.Start();
    return 0;
}
```

### Key Engine APIs

Here are the most commonly used functions available inside your game class:

#### Drawing
```cpp
Draw(x, y, olc::WHITE);                          // Single pixel
DrawLine(x1, y1, x2, y2, olc::RED);              // Line
DrawRect(x, y, w, h, olc::GREEN);                // Rectangle outline
FillRect(x, y, w, h, olc::GREEN);                // Filled rectangle
DrawCircle(x, y, radius, olc::BLUE);             // Circle outline
FillCircle(x, y, radius, olc::BLUE);             // Filled circle
DrawTriangle(x1,y1, x2,y2, x3,y3, olc::YELLOW); // Triangle outline
FillTriangle(x1,y1, x2,y2, x3,y3, olc::YELLOW); // Filled triangle
DrawString(x, y, "text", olc::WHITE, scale);     // Text rendering
Clear(olc::BLACK);                                // Clear entire screen
```

#### Input
```cpp
// Keyboard
GetKey(olc::Key::SPACE).bPressed;   // True on the frame the key is pressed
GetKey(olc::Key::SPACE).bHeld;      // True while the key is held down
GetKey(olc::Key::SPACE).bReleased;  // True on the frame the key is released

// Mouse
GetMouseX();  GetMouseY();                        // Mouse position
GetMouse(olc::Mouse::LEFT).bPressed;              // Mouse button state
GetMouseWheel();                                   // Scroll wheel delta
```

#### Sprites & Decals
```cpp
// Load a sprite from a PNG file
olc::Sprite* sprite = new olc::Sprite("assets/player.png");
olc::Decal*  decal  = new olc::Decal(sprite);  // GPU-resident version

// Draw sprites
DrawSprite(x, y, sprite);
DrawDecal({float(x), float(y)}, decal);

// Draw with transformations (rotation, scaling)
DrawRotatedDecal(position, decal, angle, center, scale);
```

#### Screen Info
```cpp
ScreenWidth();    // Window width in game pixels
ScreenHeight();   // Window height in game pixels
```

#### Colors
```cpp
olc::Pixel color(r, g, b, a);  // Custom color (0-255 each)

// Built-in colors:
olc::RED, olc::GREEN, olc::BLUE, olc::WHITE, olc::BLACK,
olc::YELLOW, olc::CYAN, olc::MAGENTA, olc::GREY,
olc::DARK_RED, olc::DARK_GREEN, olc::DARK_BLUE, // ... etc.
```

### Game Architecture Tips

1. **Use `fElapsedTime`** — The `OnUserUpdate` parameter gives you the delta time in seconds. Always multiply movement/physics by this value for frame-rate independent behavior.

2. **State machines** — Use an enum for game states (MENU, PLAYING, PAUSED, GAME_OVER) as shown in the Asteroids example.

3. **Object pooling** — Pre-allocate arrays of entities (bullets, particles, enemies) instead of using `new`/`delete` at runtime. See how Asteroids uses `std::array` pools.

4. **Separation of concerns** — Keep `update()` and `draw()` as separate methods called from `OnUserUpdate()`.

---

## Building & Compiling

### Prerequisites by Platform

| Platform | Compiler | Required Libraries |
|----------|----------|-------------------|
| **Linux** | g++ or clang++ (C++17) | `libx11-dev`, `libgl-dev`, `libpng-dev`, `libpthread-stubs0-dev` |
| **macOS** | clang++ (Xcode CLT) | `libpng` (via Homebrew), OpenGL & GLUT (built-in frameworks) |
| **Windows** | MSVC (Visual Studio 2019+) | Built-in (Win32, OpenGL) |

### Linux

**Install dependencies (Ubuntu/Debian):**
```bash
sudo apt update
sudo apt install build-essential libx11-dev libgl-dev libpng-dev
```

**Install dependencies (Fedora/RHEL):**
```bash
sudo dnf install gcc-c++ libX11-devel mesa-libGL-devel libpng-devel
```

**Install dependencies (Arch):**
```bash
sudo pacman -S base-devel libx11 mesa libpng
```

**Build and run:**
```bash
make
./my_game
```

**Or compile manually:**
```bash
g++ -o my_game main.cpp -lX11 -lGL -lpthread -lpng -std=c++17 -O2 -march=native
./my_game
```

### macOS

**Install dependencies:**
```bash
# Install Xcode Command Line Tools (if not already installed)
xcode-select --install

# Install libpng via Homebrew
brew install libpng
```

**Build and run:**
```bash
make
./my_game
```

**Or compile manually:**
```bash
clang++ -o my_game main.cpp \
    -framework OpenGL -framework GLUT \
    -lpng -lpthread \
    -std=c++17 -O2 \
    -Wno-deprecated-declarations
./my_game
```

> **Note:** macOS deprecates GLUT/OpenGL in favor of Metal, but they still work fine. The `-Wno-deprecated-declarations` flag silences the warnings.

### Windows

**Option 1: Using the provided build scripts**

First, open a Visual Studio Developer Command Prompt (or run `tools\setup_env.bat`), then:
```cmd
tools\build.bat
```

**Option 2: Manual compilation with MSVC**
```cmd
cl /EHsc /std:c++17 /O2 main.cpp /Fe:my_game.exe ^
    user32.lib gdi32.lib opengl32.lib gdiplus.lib
```

**Option 3: Using MinGW (g++ on Windows)**
```bash
g++ -o my_game.exe main.cpp -luser32 -lgdi32 -lopengl32 -lgdiplus -lgdi32 -lstdc++fs -std=c++17 -O2
```

**Option 4: Release/optimized build**
```cmd
tools\build_release.bat
```

### Emscripten (WebAssembly — run in browser)

```bash
# Install Emscripten SDK first: https://emscripten.org/docs/getting_started
source /path/to/emsdk/emsdk_env.sh

em++ -o game.html main.cpp \
    -std=c++17 -O2 \
    -s USE_LIBPNG=1 \
    -s ALLOW_MEMORY_GROWTH=1 \
    --shell-file shell.html

# Serve locally
python3 -m http.server 8080
# Open http://localhost:8080/game.html
```

---

## Debug vs Release Builds

| Flag | Purpose |
|------|---------|
| `-O0 -g` | Debug: no optimization, full debug symbols |
| `-O2 -march=native` | Release: optimized for your CPU |
| `-DENGINE_SLOW=1` | Enable slow-path assertions and safety checks |
| `-DENGINE_INTERNAL=1` | Enable internal debug tools (cycle counters, file I/O) |

**Debug build with Makefile:**
```bash
make debug
```

---

## Controls (Asteroids Game)

| Key | Action |
|-----|--------|
| ← → | Rotate ship |
| ↑ | Thrust |
| Space | Fire |
| Escape | Pause |
| R | Restart (game over) |

---

## License

This project is for educational purposes.
