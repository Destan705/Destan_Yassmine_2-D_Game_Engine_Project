# My Game

A C++20 game project for Destan & Yassmine's 2D Game Engine.

## Where to work

- `assets/`: scenes, textures and audio for your game.
- `src/game.cpp`: game-wide logic and behavior registration. Keep the three exported functions at the bottom.
- `src/behaviors/`: custom behavior classes. `ExampleMove` demonstrates horizontal movement with the arrow keys.
- `CMakeLists.txt`: builds gameplay against the engine SDK. New `.cpp` files under `src/` are discovered automatically; register new behaviors in `game.cpp`.
- `project.json`: selects the startup scene and, after a build, the gameplay library.

## Build gameplay

After editing gameplay code, stop Play mode and click Build Game in the editor
(or select Build & Open from the startup screen). Save or discard scene changes
when prompted, review the build output and select Open Game. On failure, fix
and retry or open the previous working build when available.

For the command-line alternative, close this game's engine session and run the
engine's build command, replacing both paths with your actual paths:

```cmd
"C:\path\to\engine\build-mingw\bin\game_engine.exe" --build-project "C:\Projects\MyGame"
```

The engine uses its recorded CMake and compiler settings and reuses
`.game-build/workspace/` for incremental compilation. It copies each new module
into `.game-build/releases/` and updates `project.json` only after validation.
The active and one previous managed release are retained. Older recognized
releases are cleaned after a successful build. If the build fails, the previous
working library is not replaced. For a clean build, close the project and delete
only `.game-build/workspace/`. Never remove the active release or session lock
file. Legacy build directories are left untouched. Read
the compiler output, fix the code and retry. Open the project again after a
successful build. The automatic builder currently requires a single-config
engine build and installed matching build tools.

## Manual build (optional)

You can open this project in the editor before compiling any gameplay. Use the same C++ compiler, platform, architecture, C++ runtime and build type as the engine SDK. You need CMake and a compatible build tool installed.

From this project directory, for the default MinGW engine build on Windows:

```cmd
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER="C:/MinGW/bin/g++.exe" -DEngineSDK_DIR="C:/path/to/engine/build-mingw/sdk/cmake"
cmake --build build
```

Replace the compiler and SDK paths with your actual paths. On macOS/Linux, use the matching compiler and generator instead. If the engine uses a nonempty build type, pass the same `-DCMAKE_BUILD_TYPE` value; use the matching SDK configuration directory for a multi-config engine build. The game build itself uses a single-config generator.

The generated `build/gameplay-library.txt` contains the actual module filename. After a successful build, add a `gameplayLibrary` string to `project.json` with the path relative to this project, for example `build/gameplay.dll` on Windows. Keep the other configuration fields. Reopen the project in the engine. Close the engine before recompiling a loaded gameplay library.

To try the example, create an entity with a Transform and attach the `ExampleMove` behavior in the Inspector. Add a sprite or collider outline to see movement. Save, press Play, focus the viewport and use the left/right arrow keys.

Only build and load projects you trust; CMake scripts and gameplay libraries execute native code.
