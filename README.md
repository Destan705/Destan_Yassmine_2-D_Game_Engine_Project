# 2D Game Engine & Scene Editor

A C++20 engine and desktop editor by **Destan and Yassmine**. Build a scene, attach C++ behaviors, press Play, then stop to return to your original scene. You can compile a game's code independently of the engine.

![Editor with the ship selected, its Transform and Collider in the Inspector, and the scene in the center](docs/images/editor.png)

*Offscreen preview of [Orbit](examples/orbit), an editable scene rendered with a software test backend. Open it with **Open Project**. The playable sample is Coin Collection.*

## Try the sample

You need Git, CMake 3.20 or newer, a C++20 compiler and a build tool. The first configure downloads SDL3, Dear ImGui, nlohmann/json and GoogleTest. Use a single-configuration generator such as MinGW Makefiles, Unix Makefiles or Ninja for gameplay builds.

```sh
git clone https://github.com/Destan705/Destan_Yassmine_2-D_Game_Engine_Project.git
cd Destan_Yassmine_2-D_Game_Engine_Project
```

**Windows · Command Prompt with MinGW on PATH**

```cmd
cmake -S . -B build-editor -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DENGINE_EDITOR=ON
cmake --build build-editor --parallel 4
build-editor\bin\game_engine.exe
```

**Linux or macOS · Terminal**

On Linux, install the SDL development dependencies listed in [CI](.github/workflows/ci.yml). On macOS, install the Xcode command line tools.

```sh
cmake -S . -B build-editor -G "Unix Makefiles" -DENGINE_EDITOR=ON
cmake --build build-editor --parallel 4
./build-editor/bin/game_engine
```

1. Choose **Open Sample Game**, press **F1** and click inside **Scene View** to give the game keyboard focus.
2. Use **W A S D** to collect coins. Watch the score in the Console.
3. Press **F1** to pause or resume. Click **Stop** to bring the coins back and restore the scene you were editing.

The sample editor saves into the repository's `assets/` folder. Use **File → Save Scene As** with a new path such as `scenes/practice.json` before experimenting.

## Make your first project

1. Choose **Create Project** with a new name and an existing parent folder. The launcher creates a project with an empty scene, a CMake target and starter C++ code.
2. Click **Build Game**, then **Open Game** when the build succeeds. This registers the starter behavior, `ExampleMove`.
3. Copy [ship.png](examples/orbit/assets/textures/ship.png) into your project's `assets/textures/` folder. In **Entities**, click **+ Create Entity** and rename it `Player`.
4. In **Inspector → Transform**, set X and Y to 100, Width to 80 and Height to 56. Click **Apply**. A new entity starts with zero size.
5. Under **Sprite**, enter `textures/ship.png`. Texture paths are relative to `assets/`. Click **Add Sprite**. Under **Behaviors**, select `ExampleMove` and click **Add Behavior**.
6. Save, press **F1**, click the viewport and use **Left** and **Right** to move. Stop to restore the starting position.

Use **File → New Scene** to create another level. **Duplicate** copies a selected entity at the same position, so change its X or Y to see both. Creating a scene leaves the project's `startupScene` unchanged.

## How it works

```mermaid
flowchart TD
    L[Launcher] -->|Built-in sample| G[GameApp]
    L -->|Independent project| M[Gameplay module]
    M --> G
    G -->|Registers behaviors| R[Behavior registry]
    R --> S[Scene loader]
    J[Scene JSON] --> S
    S --> A[Active scene]
    E[Dear ImGui editor] -->|Edit or play a copy| A
    A --> C[Entities and components]
    C -->|Sprites and animation| D[SDL3 renderer]
    C -->|Collider pairs| X[Enter, Stay, Exit]
    X -->|Callbacks| G
```

| System | Design choice |
| --- | --- |
| [Scene ownership](include/scene/scene.h) | A scene owns entities. Each entity owns one component per concrete type. IDs are local to the scene. |
| [Play mode](src/editor/play_session.cpp) | Play builds an in-memory copy. Stop restores the original scene, selection and unsaved state. |
| [Assets](src/assets/asset_manager.cpp) | Sprites share textures by normalized path. JSON stores paths instead of renderer handles. The engine loads PNG, BMP and JPEG images and plays WAV effects. |
| [Collisions](src/gameplay/collision_events.cpp) | The engine compares axis-aligned bounds and tracks pairs across frames. Behaviors can request removal during a callback. The engine applies removals after dispatch. |
| [Gameplay builds](src/core/project_builder.cpp) | CMake compiles a module against the engine SDK. The builder validates a new release before updating the project configuration. |

The editor can configure registered C++ behaviors. Rebuilding gameplay restarts the session. The engine detects overlaps without resolving physics. Live code reload and one-click game export are outside this project's scope.

## Tests and further reading

```sh
ctest --test-dir build-editor --output-on-failure
```

- [Build and project guide](docs/getting-started.md) covers standalone builds, external projects, the SDK and troubleshooting.
- [Project format](docs/project-format.md) and [scene format](docs/scene-format.md) describe the JSON contracts.
- [Verification checklist](docs/phase6a-verification.md) covers regression tests, gameplay compilation and manual editor checks.

## Contributors and credits

Destan and Yassmine designed, implemented and tested this learning project together. We used AI tools to assist development and reviewed the results as part of our workflow.

Built with SDL3, Dear ImGui, nlohmann/json, GoogleTest and CMake. The editor bundles [Inter under the SIL Open Font License](editor_resources/fonts/OFL.txt).
