# Destan & Yassmine's 2D Game Engine

A lightweight 2D game engine and visual scene editor built by **Destan and Yassmine** using **C++20, SDL3, and Dear ImGui**. We built this project to learn how game engines work, practise software architecture, and collaborate on a C++ codebase.

The project has reached **Phase 6A**, with independent C++ gameplay projects, a reusable engine SDK, graphical project creation and compilation, incremental builds and safe editor-session restarts. The visual editor, reusable gameplay behaviors, scene persistence and isolated Play/Pause/Stop workflow build on earlier phases. Both editor-enabled and standalone builds are supported. Cross-platform verification is in progress.

## Quick start

1. Build the engine with `ENGINE_EDITOR=ON` using CMake and a supported C++20 toolchain.
2. Run the launcher and create a project in an existing parent directory.
3. Edit `src/game.cpp` and `src/behaviors/` in your preferred IDE.
4. Stop gameplay and select **Build Game**, or use **Build & Open** from the project selector.
5. Open the compiled project, attach registered behaviors in the Inspector, save and play.

See [Project format](docs/project-format.md), [Scene format](docs/scene-format.md) and [Phase 6A verification](docs/phase6a-verification.md) for the file contracts, test commands and current limitations.

## Opening an external project (Phase 6A.1)

The optional `--project` argument accepts a directory containing `project.json`
and `assets/`. The project file is outside the assets directory, and its
`startupScene` remains relative to `assets/` (for now, inside `scenes/`).

```text
MyGame/
  project.json
  assets/
    scenes/
      start.json
```

Example `project.json`: `{"version": 1, "startupScene": "scenes/start.json"}`.

```cmd
.\build-editor\bin\game_engine.exe --project "C:\Projects\MyGame"
.\build-mingw\bin\game_engine.exe --project "C:\Projects\MyGame"
```

Without arguments, an editor build shows the project selector and a standalone
build continues using the built-in sample project. External projects use their
own compiled gameplay library if configured, or an empty GameApp otherwise.
Older external copies of the coin game must migrate their gameplay code to a
module; copying its assets alone no longer selects CoinGame. Independent
projects do not need `test.bmp` unless their own scenes reference it.

## Creating a project (Phase 6A.2)

Create a new project in an existing parent directory:

```cmd
.\build-mingw\bin\game_engine.exe --create-project "C:\Projects\MyNewGame"
```

The destination must not already exist. The command creates the following
layout (including Phase 6A.6A starter files) and exits without opening an SDL
window or the editor:

```text
MyNewGame/
  project.json
  CMakeLists.txt
  README.md
  .gitignore
  assets/
    scenes/
      main.json
    textures/
    audio/
  src/
    game.cpp
    behaviors/
      example_behavior.h
      example_behavior.cpp
```

The project configuration uses version 1 and points to `scenes/main.json`,
a version-2 scene with an empty entity array. Open it with `--project` (use
an editor-enabled build to edit and save the scene):

```cmd
.\build-editor\bin\game_engine.exe --project "C:\Projects\MyNewGame"
```

Project creation does not overwrite existing destinations. If file creation
fails after creating the root, a partial project directory may remain; inspect
it before removing it or choosing a new destination. New projects have no
compiled gameplay library and open with an empty GameApp. See Phase 6A.6A for
compiling the generated starter code.

## Project selection screen (Phase 6A.3A)

Launch an editor-enabled build without arguments to open the project selector.
Enter a project name and an existing parent directory to create a project, or
enter the directory of an existing project to open it. The selector validates
project configurations and displays errors without leaving the screen. A new
project opens in the editor automatically. Open Sample Game uses the built-in
sample; Exit closes the application without launching the engine.

The selector closes its temporary SDL window before starting the actual editor.
The `--project` and `--create-project` commands still work in both build modes.
Standalone builds do not show the selector.

### Folder browsing and recent projects (Phase 6A.3B)

Use Browse beside either directory field to select a folder through the
operating system, or enter the path manually. Canceling the dialog keeps the
previous input. The selector waits for an active dialog to finish before
closing its window.

The selector keeps up to five recently selected projects, newest first.
Selecting a project that is already listed moves it to the top. Remove only
removes the entry from history, not the project files. Missing projects can
be removed from the list, and opening one reports an error.

History and the last successful create/open locations are saved in
`project_preferences.json` under the writable SDL preference directory for
`DestanAndYassmine/2DGameEngine` (for example, under AppData/Roaming on Windows).
The built-in sample and CLI launches are not recorded. Invalid or unavailable
preferences do not prevent using the editor. Native folder dialogs depend on
OS support; manual path entry remains available.

## Engine and game build separation (Phase 6A.4A)

The build now separates reusable engine systems into the `engine_core` shared
library, built-in game code into the `sample_games` static library, and the
entry point into the `game_engine` executable. Both the launcher and the sample
games link against the same engine library. The engine library has no sample
game source files or sample include directories. Editor builds include the
editor implementation in `engine_core`; standalone builds leave it out.

The executable remains in `build-mingw/bin/` (or the equivalent build folder).
On Windows, the engine DLL is in `bin/` alongside the executable and SDL3 DLL;
its import library and the sample static library are in `lib/`. On macOS and
Linux, the engine shared library is in `lib/` and CMake handles the build-tree
runtime search path. Keep the shared library available when running the engine.

Project creation, selection and the sample gameplay workflow are unchanged.
The launcher instantiates `CoinGame` only for the built-in sample. Use
matching compiler and build configurations for C++ consumers;
Windows support is currently targeted at our MinGW toolchain.

## Engine SDK (Phase 6A.4B)

Building the engine also generates `sdk/include/` and
`sdk/cmake/EngineSDKConfig.cmake` in the build directory. The SDK provides
selected gameplay headers and a CMake imported target, `EngineSDK::engine_core`,
which links to the existing engine library in `bin/` or `lib/`. It does not
compile engine sources or copy a second engine library. The SDK excludes sample
and editor headers, and does not expose SDL or ImGui as gameplay dependencies.

Build the SDK explicitly if needed:

```cmd
cmake --build build-mingw --target engine_sdk
```

The independent example can be copied outside the engine repository. From the
engine repository root, using the same MinGW toolchain and build type as the
engine (the default build type is empty unless configured otherwise):

```cmd
cmake -S examples/sdk_game -B build-mingw/sdk-example -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER="C:/MinGW/bin/g++.exe" -DEngineSDK_DIR="%CD%/build-mingw/sdk/cmake"
cmake --build build-mingw/sdk-example
```

For macOS or Linux, use your matching compiler and generator, and pass the
absolute path to the SDK's `cmake/` directory instead. If the engine was built
with a multi-configuration generator, the SDK is under `sdk/<configuration>/`;
use that specific SDK and matching `CMAKE_BUILD_TYPE` with a single-configuration
generator for the example. Use compatible architecture, C++ runtime and ABI
options as well as the same compiler version. The SDK is tied to the engine
build, not a standalone installed package: keep its relative layout with the
engine library and rebuild gameplay after incompatible engine changes.

The example builds a gameplay module exporting `createGame`, `destroyGame`
and `getGameplayApiVersion`. It registers `ExampleMove`, a behavior that moves
an entity with the arrow keys. Its build directory is also an openable project.
New projects also receive starter C++ code as described in Phase 6A.6A.

## Dynamic gameplay module loader (Phase 6A.5A)

`GameModule` uses SDL to load an independently compiled gameplay library and
resolve its `createGame`, `destroyGame` and `getGameplayApiVersion` entry points.
All three functions must exist and the API version must match before a game
object is created. The module owns the game and destroys
it through `destroyGame` before unloading the library. The entry points must
use the matching C++ ABI; `destroyGame` must not throw. All behaviors, scenes
and registered factories that reference module code must be destroyed before
the module itself. Only load trusted native code; this is not a sandbox.

After building the independent example above, build the manual check from the
engine build directory configuration:

```cmd
cmake --build build-mingw --target module_check
.\build-mingw\bin\module_check.exe ".\build-mingw\sdk-example\libexample_game.dll"
```

The check creates a GameApp, registers and starts ExampleMove, cleans up the
behavior and registry, destroys the game and unloads the module. Passing a
missing library or a library without the required entry points should fail
with an error and a nonzero exit code. On macOS/Linux use the corresponding
module filename and executable. This check does not start the engine loop or
open a window.

## External gameplay projects (Phase 6A.5B)

An independent project can optionally specify `gameplayLibrary` in its
version-1 `project.json`. The scene path is relative to `assets/`; the gameplay
library path is relative to the directory containing `project.json`:

```json
{
    "version": 1,
    "startupScene": "scenes/main.json",
    "gameplayLibrary": "build/libmy_game.dll"
}
```

Use the actual library filename for your operating system. The path must be
nonempty, relative, contain no `..` components and resolve to an existing
regular file inside the project directory. Omitting `gameplayLibrary` opens
an empty GameApp. A configured but missing or invalid library is an error,
not a silent fallback. Configuration errors are shown in the startup selector;
errors while loading the module are reported at startup in the terminal.

The module must export `getGameplayApiVersion` returning `GAMEPLAY_API_VERSION`
from the SDK's `gameplay_api.h` (currently 1), as well as the existing create
and destroy functions. Rebuild old modules with the new SDK and entry point.
Increase the version when introducing incompatible gameplay interfaces. This
check supplements, but does not replace, matching compiler, architecture,
build configuration and C++ ABI requirements. Load only trusted native code.
The module must remain alive until the engine session ends; game destructors
must not use engine resources that have already been destroyed.

To try the independent example, rebuild the engine and then its SDK game:

```cmd
cmake --build build-mingw
cmake --build build-mingw/sdk-example
.\build-mingw\bin\game_engine.exe --project ".\build-mingw\sdk-example"
```

If the SDK example has not yet been configured, use the SDK configure command
in Phase 6A.4B first. The example generates `project.json` with the correct
module filename and copies a starter scene into `sdk-example/assets/scenes/`
if one does not exist. You can also select the build directory in the startup
screen. In the editor, select Example Player, enable collider outlines or
add a sprite, press Play, focus the viewport and hold Left or Right. Inspect
its X position and verify that Stop restores the original scene. The starter
entity has a collider but no sprite, so it is not textured by default. Save
and reopen the scene to verify behavior persistence. Existing scene edits
are retained on reconfiguration; delete the generated scene if you want to
regenerate the starter scene (back up edits first). The generated project
configuration is managed by CMake. Standalone execution uses the same module
without the editor. Rebuild modules against the matching SDK before switching
between incompatible builds. Automatic compilation and hot reloading are not
part of this milestone.

## Starter gameplay projects (Phase 6A.6A)

Both CLI and graphical creation copy six starter files from
`templates/game_project/`, packaged next to the engine executable by the
`project_templates` build target. The launcher build refreshes these files
without recompiling the engine just for a template change. Project creation
checks that all required templates exist before creating the destination.
Existing projects are not changed and no compiler is needed to create or open
a new project. The starter scene is empty and `project.json` does not yet
reference gameplay.

The generated `src/game.cpp` exports all three gameplay entry points and
registers `ExampleMove`. Add behavior implementations under `src/behaviors/`
and register them in `game.cpp`. CMake discovers `.cpp` files under `src/`.

To compile a generated project manually, from the engine repository root
(use a new destination and a matching compiler/build type):

```cmd
.\build-mingw\bin\game_engine.exe --create-project ".\build-mingw\template-check"
cmake -S build-mingw/template-check -B build-mingw/template-check/build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER="C:/MinGW/bin/g++.exe" -DEngineSDK_DIR="%CD%/build-mingw/sdk/cmake"
cmake --build build-mingw/template-check/build
```

The template builds a module named `gameplay` (for example `gameplay.dll` on
Windows). `build/gameplay-library.txt` records the platform-specific filename.
After a successful build, add `"gameplayLibrary": "build/gameplay.dll"` to
the new project's `project.json` on Windows, keeping its version and startup
scene. Use the recorded filename on other platforms. Reopen the project and
attach `ExampleMove` to an entity with a Transform. Close the project before
rebuilding its loaded module. The automatic build command below is now the
recommended workflow; the manual instructions remain available for debugging.

## Automatic gameplay builds (Phase 6A.6B)

For a project generated from the starter template, close its engine session and
run the following from the engine repository root:

```cmd
.\build-mingw\bin\game_engine.exe --build-project ".\build-mingw\template-check"
```

The launcher reads `build_settings.json` beside the executable, uses the
matching SDK, compiler, generator and build type, and captures CMake output
and errors. The generated project's CMake target must be `gameplay` and its
`gameplay-library.txt` must name the module in the build directory. CMake reuses
`.game-build/workspace/` for incremental builds. The builder copies the module
into a new directory under `.game-build/releases/`, checks its entry points,
API version and game creation, and only then publishes its project-relative
path in `project.json`. All other JSON fields are preserved. A failed configure, compile or module validation leaves the
previous configuration and library unchanged; an old missing DLL does not
prevent rebuilding. The process returns a nonzero exit code on failure.

Open the project normally after a successful build:

```cmd
.\build-mingw\bin\game_engine.exe --project ".\build-mingw\template-check"
```

Use a single-configuration engine build with the recorded CMake/compiler/build
tool installed. The recorded absolute tool paths are specific to this engine
build; reconfigure the engine if the tools move. Custom toolchain/ABI flags may
need manual configuration. Build output is collected until each process exits;
there is no live streaming, cancellation or concurrent-build support yet.
After a successful publication, the builder retains the active release and one
previous managed release (prefer the previously active library when available).
Older recognized releases are removed; unexpected files and older `build-N/`
directories from the original builder are not automatically deleted. Delete
legacy directories manually only after confirming they are not referenced or in
use. Failed builds keep the reusable workspace but do not publish a release.
Changing the engine build settings or moving the project resets the owned
workspace; for a clean build, close the project and delete only `workspace/`.

An operating-system lock in `.game-build/session.lock` prevents two updated
engine sessions or builds from accessing the same project simultaneously. The
file remains on disk; the lock is released automatically on process exit.
Do not delete the lock file or run older launchers against the same project
while building. External projects need write access to `.game-build/`. Only
build and load trusted projects: build scripts and native gameplay code are not
sandboxed. Modules with custom runtime dependencies may require additional
packaging beyond copying the gameplay library.

## Graphical gameplay builds (Phase 6A.6C)

In an editor build, select Build & Open from the project selector or a recent
project. A separate build window keeps rendering while a worker compiles and
validates the module. When compilation finishes, review or copy the output and
choose Open Game. If the build fails, Retry runs the same project again;
Open Previous Build is available when the configured library still exists.
An uncompiled project may be opened without gameplay. Back to Projects returns
without starting a game. Closing the build window during compilation waits for
the current attempt to finish safely before returning to the selector.

Inside an independent project with a CMakeLists.txt, stop Play mode and select
Build Game in the toolbar or Project menu. Save, Discard or Cancel if the scene
has unsaved changes. A failed save or Cancel keeps the current session open.
The launcher ends the engine session, unloads the module, releases the project
lock and opens the build window. Opening the game from the build result resumes
the previously saved scene, without changing project.json's startup scene.
Temporary editor state such as entity selection is not retained. Build Game is
unavailable for the built-in sample, Play/Pause, and pending scene dialogs.

The previous module is preserved on compilation or validation failure. A
successfully compiled module can still be incompatible with saved behaviors;
scene-load errors are reported and the graphical launcher returns to projects.
There is no live streaming, cancellation or hot reloading in this version.
Gameplay constructors and exported entry points must not require the main UI
thread, since validation can occur on the build worker. Only build trusted code.

## Current Features

### Engine and Runtime

- **Core engine:** Initialization, a game loop, delta-time-based updates, rendering, and clean shutdown.
- **Input:** Keyboard support for held, newly pressed, and released keys, with editor-aware gameplay input routing.
- **Entities and components:** Entities contain reusable components, including Transform, Sprite, Animation, Collider, and Behavior components.
- **Scene management:** `SceneManager` owns the active scene, and `EventDispatcher` notifies subscribers when a scene changes.
- **Rendering and asset management:** SDL3 rendering, BMP textures, sprite-sheet source rectangles, and an `AssetManager` that caches textures by normalized asset-relative path.
- **Animation:** Timed sprite-sheet frames, looping and non-looping playback, pause, resume, and restart.
- **Collision detection:** Axis-aligned bounding box (AABB) overlap detection, local collider offsets, and Enter, Stay, and Exit collision events. Overlaps are detected without physics or collision resolution.
- **Audio:** Short WAV sound effects through `AudioService`.
- **Gameplay behaviors:** A `BehaviorRegistry` creates registered behaviors by name. Entities can hold multiple named behaviors through `BehaviorComponent`, with lifecycle and collision callbacks and configurable parameters.
- **Game-specific logic:** `GameApp` separates game logic from the engine, providing hooks for initialization, behavior registration, updates, scene changes, and collision events.
- **Data-driven scenes:** JSON scene loading and saving, version-1 compatibility, version-2 behavior persistence, validation, and project-configured startup scenes.

### Visual Editor

The optional editor is built with Dear ImGui and uses the same engine systems as the standalone runtime.

| Panel / Feature | Description |
| --- | --- |
| **Scene View** | Displays the scene in an embedded viewport. |
| **Hierarchy** | Select, create, rename, and delete entities. |
| **Inspector** | View and edit entity properties, including transforms, sprites, colliders, animations, and gameplay behaviors. |
| **Animation configuration** | Add, edit, and remove animations, define sprite-sheet frames, and configure frame duration and looping. |
| **Behavior configuration** | Add and remove registered behaviors and apply validated parameter changes, such as movement speed. |
| **Log Console** | View engine messages, filter by severity, search logs, and use basic console commands. |
| **Statistics** | View FPS, average frame time, entity and collider counts, overlap pairs, cached textures, and sprite draw counts. |
| **Collider overlay** | Toggle visualization of collider bounds. |
| **Scene file management** | Open, Save, and Save As JSON scenes, with unsaved-change tracking and confirmation prompts. |
| **Play / Pause / Stop** | Test gameplay in a temporary runtime copy without modifying the edited scene. |

### Play Mode

| Mode | Description |
| --- | --- |
| **Edit** | Create and configure entities and save or open scenes. The game simulation is stopped. |
| **Playing** | Run a temporary copy of the edited scene. Editing controls are disabled. |
| **Paused** | Freeze the runtime copy. Editing controls remain disabled. |
| **Stop** | Discard the runtime copy and restore the original edited scene and its dirty state. |

Changes made during gameplay, such as player movement or entity removal, do not overwrite the edited scene. Uncommitted Inspector parameter edits are not saved or copied into Play mode.

## Sample Games

### Coin Collection Game

The second sample game demonstrates how to build a new game using the existing engine, editor, and gameplay behavior system.

- Move Mario using **W / A / S / D** and collect the animated coins.
- Each coin disappears when collected, plays a pickup sound, and awards one point.
- The score and victory message are logged to the console. Victory occurs when all collectible entities in the level have been collected.
- In the editor, Stop restores the original scene. Starting Play again resets the score and makes all coins available again.
- Coins are identified by their assigned `CoinBehavior`, not by their entity names, so the level can be adjusted without changing the gameplay code. The player is currently identified by the name `mario`.

The sample's `CoinGame` class inherits from `GameApp`, registers `KeyboardMove` and `CoinBehavior`, and manages the score, victory condition, and pickup audio. Each `CoinBehavior` instance handles its own collision events, prevents duplicate collection, requests deferred entity removal, and notifies the game. The engine itself does not need to know the rules of the coin game.

### Original Phase 3 Demo

The original demo uses `assets/scenes/phase3-demo.json`. It includes an animated player, a stationary trigger, and configurable keyboard movement through `KeyboardMove`.

Move the player into the trigger to play a sound once when the overlap begins. Leave and enter again to trigger another sound. The sound logic belongs to the demo game rather than the reusable engine.

### Switching Between Games

For now, the game application is selected in `src/main.cpp`, and the startup scene is selected through `assets/project.json`. There is no runtime game selector yet.

| Game | GameApp in `main.cpp` | Startup scene |
| --- | --- | --- |
| Coin Collection | `CoinGame` (header: `coin_game.h`) | The saved coin game scene |
| Phase 3 Demo | `Phase3DemoGame` (header: `phase3_demo_game.h`) | `scenes/phase3-demo.json` |

1. Include the appropriate game header in `src/main.cpp`, instantiate that game class, and pass it to `engine()`.
2. Set `startupScene` in `assets/project.json` to the corresponding scene, using its actual path relative to `assets/`. If you maintain a separate coin game configuration, copy its settings into `project.json`.
3. Rebuild the desired editor or standalone configuration and launch it using the instructions below.

Both games' source files must be included in the build. Keep the original demo scene and its assets intact when switching to the coin game. The selected game must register all behaviors referenced by its startup scene. Independent project selection and loading are planned for a future phase.

### Editor Controls

| Control | Action |
| --- | --- |
| **Play button / F1** | Start Play mode; toggle Pause and Resume once playing. |
| **Stop button** | End Play mode and restore the edited scene. |
| **W / A / S / D** | Move the player during Play mode (click the Scene View to focus gameplay input). |
| **File > New Scene** | Type a name such as `Level 2` to create and open `assets/scenes/Level 2.json`. Existing files are refused. The startup scene stays unchanged. |
| **Entities > Duplicate** | Select an entity to copy its settings into a new, selected entity at the same position. Move it with the Inspector. |
| **File > Open Scene** | Open an existing scene in Edit mode. |
| **File > Save Scene / Save Scene As** | Save the edited scene. Save As asks before replacing another scene. |
| **View > Show Collider Bounds** | Toggle collider visualization. |
| **Close window** | Exit, with confirmation if there are unsaved changes. |

The console supports `help`, `clear`, `pause`, and `resume`.

### Standalone Runtime Controls

| Control | Action |
| --- | --- |
| **W / A / S / D** | Move the animated player. |
| **F5** | Save the current runtime scene to a separate saved-scene file. |
| **F9** | Reload the saved scene. |
| **Close window** | Exit the engine. |

For the original Phase 3 demo, F5 writes `scenes/phase3-demo-saved.json` inside the executable's copied `assets` directory. F9 loads that file and warns if it does not exist. The original startup scene is not overwritten by these shortcuts.

Reloading recreates component and behavior instances and clears collision history. If a scene fails validation or cannot be loaded, it does not replace the active scene.

## Scene and Project Configuration

The startup scene is selected in `assets/project.json`. For example, to select the original Phase 3 demo:

```json
{
    "version": 1,
    "startupScene": "scenes/phase3-demo.json"
}
```

The project configuration format remains version 1. Scene files use a separate version number: the engine loads versions 1 and 2 and saves version 2.

Example version-2 scene:

```json
{
    "version": 2,
    "name": "Movement Demo",
    "entities": [
        {
            "name": "Player",
            "transform": { "x": 100, "y": 100, "width": 50, "height": 50 },
            "sprite": { "texture": "test.bmp" },
            "behaviors": [
                {
                    "name": "KeyboardMove",
                    "parameters": { "speed": 200.0 }
                }
            ]
        }
    ]
}
```

`KeyboardMove` is registered by both sample games and uses a finite, non-negative speed in pixels per second. Game code must register any custom behaviors before loading scenes that use them.

Scene files store entity names, component configuration, and behavior names and parameters, not runtime entity IDs, texture handles, animation progress, audio state, collision history, the current game score, or per-coin collection flags. Unknown behaviors, duplicate behavior names on an entity, and invalid parameters are rejected.

See [Scene File Format](docs/scene-format.md) for more information.

## Requirements

- A **C++20-compatible compiler** (MinGW-w64 `g++`, Clang, or MSVC)
- **CMake 3.20** or newer
- **Git**
- A compatible build tool (MinGW Make, Make, Ninja, or Visual Studio)

CMake downloads the following dependencies during the initial configuration:

| Dependency | Purpose |
| --- | --- |
| SDL3 | Window management, input, rendering, and audio |
| Dear ImGui | Visual editor (only when `ENGINE_EDITOR=ON`) |
| nlohmann/json | Project and scene serialization |
| GoogleTest | Automated testing |

An internet connection is needed for the first configuration. Linux may also require SDL3 system development packages; see the [CI workflow](.github/workflows/ci.yml) for the Ubuntu dependencies.

## Build and Run

### 1. Clone the repository

```sh
git clone https://github.com/Destan705/Destan_Yassmine_2-D_Game_Engine_Project.git
cd Destan_Yassmine_2-D_Game_Engine_Project
```

If the latest Phase 5 changes have not yet been merged into the default branch, check out the appropriate development branch before building.

The `ENGINE_EDITOR` CMake option controls whether the editor is included. Use separate build directories to keep both configurations available.

### 2. Windows — MinGW

Ensure that `g++` and `mingw32-make` are available on your `PATH`.

**Build and run the editor:**

```cmd
cmake -S . -B build-editor -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DENGINE_EDITOR=ON
cmake --build build-editor
.\build-editor\bin\game_engine.exe
```

**Build and run the standalone game:**

```cmd
cmake -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DENGINE_EDITOR=OFF
cmake --build build-mingw
.\build-mingw\bin\game_engine.exe
```

Specifying the MinGW generator prevents CMake from selecting NMake or another incompatible build tool.

### 3. Linux / macOS

**Build and run the editor:**

```sh
cmake -S . -B build-editor -DENGINE_EDITOR=ON
cmake --build build-editor
./build-editor/bin/game_engine
```

**Build and run the standalone game:**

```sh
cmake -S . -B build -DENGINE_EDITOR=OFF
cmake --build build
./build/bin/game_engine
```

### 4. Subsequent builds

After the initial configuration, you normally only need to run `cmake --build build-editor`, `cmake --build build-mingw` (Windows standalone), or `cmake --build build` (Linux/macOS standalone) after code changes.

If an existing build directory was configured with a different generator, use a new build directory or remove the old generated directory if you no longer need its contents. CMake cannot switch generators within an existing build cache.

For multi-configuration generators such as Visual Studio, specify the configuration when building (for example, `--config Debug`). The executable may be placed inside a configuration-specific subdirectory of `bin/`.

### Asset locations

| Build | Asset location |
| --- | --- |
| **Editor** | The repository's `assets/` directory. Editor saves modify scene files there. |
| **Standalone runtime** | The copied `assets/` directory beside the executable. |

CMake copies assets beside the executable after building. If you only changed assets or project configuration and the executable did not rebuild, ensure the copied assets are refreshed before launching the standalone build. Keep that directory alongside the standalone executable when moving or sharing it. Back up runtime save files before deleting a build directory.

### Sharing a standalone game

Build with `ENGINE_EDITOR=OFF`, then package the executable, its adjacent `assets/` directory, and all required runtime libraries (including `SDL3.dll` on Windows when dynamically linked). The player does not need the editor or source code. A dedicated export tool is not implemented yet; a distributable package should be tested on a clean machine before sharing. The coin game's score and victory messages are currently logged rather than rendered as in-game UI.

## Run Tests

Run the tests for the editor configuration:

```sh
ctest --test-dir build-editor --output-on-failure
```

Run the tests for the standalone configuration (use the build directory for your platform):

```sh
# Windows
ctest --test-dir build-mingw --output-on-failure

# Linux / macOS
ctest --test-dir build --output-on-failure
```

The editor-enabled configuration includes additional editor tests. For a multi-configuration generator, add `-C Debug` (or the configuration you built).

Some tests use SDL's window and rendering systems. Headless Linux environments need a virtual display; the CI workflow uses Xvfb.

The project uses GoogleTest and GitHub Actions for automated builds, testing, and code quality checks.

### Phase 5 verification

The coin game has been run successfully in both editor-enabled and standalone configurations on Windows during development. Coin collection, score updates, victory, and restoration of the original scene on Stop were exercised manually. This is not a claim that all automated tests or cross-platform checks have passed.

Before closing the phase, verify a clean checkout, both build configurations, the original demo, scene save/reload with custom behaviors, Pause/Resume, repeated Play/Stop sessions, and the Windows/macOS workflows. Record the results in the Phase 5 verification documentation.

## Project Structure

| Path | Contents |
| --- | --- |
| `src/core/` | Engine loop and project configuration |
| `src/platform/` | SDL initialization, input, platform integration, and logging |
| `src/rendering/` | Rendering and texture drawing |
| `src/ecs/` | Entities, components, and collision detection |
| `src/scene/` | Scene management, serialization, and scene path handling |
| `src/assets/` | Asset management and texture caching |
| `src/audio/` | WAV audio playback |
| `src/events/` | Event dispatching |
| `src/gameplay/` | Gameplay behaviors, behavior registration, and collision events |
| `src/demo/` | Original Phase 3 demo-specific game logic |
| `src/samples/coin_game/` | Coin collection sample game and its custom gameplay behavior |
| `src/editor/` | Visual editor panels, editor actions, and Play session management |
| `include/` | Corresponding public headers and interfaces |
| `assets/` | Textures, audio, project configuration, and JSON scenes |
| `tests/` | GoogleTest suites for the engine and editor |
| `docs/` | Project documentation |
| `.github/workflows/` | Continuous integration |

## Development Roadmap

| Phase | Focus |
| --- | --- |
| Phase 1 | Engine loop, rendering, input, delta time, and logging |
| Phase 2 | Entities, components, scenes, and event dispatching |
| Phase 3 | Asset caching, animation, collision detection, audio, and JSON scenes |
| Phase 4 | Visual editor and scene-editing tools |
| Phase 5 | Game/engine separation, reusable behaviors, collision events, isolated Play mode, behavior persistence, and a second playable sample game |
| Phase 6 (planned) | Expand and polish engine | 

Future phase scope and ordering may change as development progresses.

## Scope and Limitations

This is a learning-focused 2D engine, not a production game engine. It currently uses AABB overlap detection rather than a physics simulation, BMP textures, WAV sound effects, and C++ gameplay behaviors. Custom behaviors are implemented and registered in C++; the editor configures registered behaviors rather than providing an integrated scripting IDE. Game selection currently requires changing the application entry point and startup configuration, then rebuilding. Runtime scene transitions, independent project loading, in-game UI, automatic backgrounds, and one-click game export are planned rather than implemented.

## Collaboration

We develop features on separate branches, review each other's changes, and integrate them into the current phase branch before merging into `main`. Each ticket identifies an implementation owner and an independent testing owner. Both developers contribute to requirements, architecture, code review, and verification. AI tools have assisted development and will be used to accelerate future feature implementation, with the developers retaining responsibility for reviewing and validating the results.