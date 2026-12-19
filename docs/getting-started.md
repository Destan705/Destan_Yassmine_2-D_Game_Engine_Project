# Building and running projects

Start with the [editor walkthrough](../README.md) to launch the sample or make a new game. Run commands from the repository root. The examples assume a single-configuration CMake build.

## Explore the editor without building a game

Choose **Open Project** and select [examples/orbit](../examples/orbit). Orbit is a static editing example with five PNG textures shared by eight entities. Select Ship, turn off collider bounds in **View** and try changing X. Use **File → Save Scene As** to keep a separate copy. The artwork is laid out for a 754 × 420 pixel viewport. Larger viewports show extra space and smaller ones can crop the edges.

Orbit has no gameplay module, so **Build Game** is disabled. To use its artwork in a playable project, follow the [starter walkthrough](../README.md).

## Standalone runtime

The standalone launcher skips the editor and runs Coin Collection by default. Keep a separate build directory for each configuration.

**Windows with MinGW**

```cmd
cmake -S . -B build-standalone -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DENGINE_EDITOR=OFF
cmake --build build-standalone --parallel 4
ctest --test-dir build-standalone --output-on-failure
build-standalone\bin\game_engine.exe
```

**Linux or macOS**

```sh
cmake -S . -B build-standalone -G "Unix Makefiles" -DENGINE_EDITOR=OFF
cmake --build build-standalone --parallel 4
ctest --test-dir build-standalone --output-on-failure
./build-standalone/bin/game_engine
```

**F5** saves a scene snapshot next to the startup scene with `-saved` appended to its stem. **F9** reloads that snapshot. It contains scene data, so game-specific state such as a score may reset.

| How you launch | Configuration and assets |
| --- | --- |
| Editor sample | Repository `assets/project.json` and `assets/` |
| Standalone sample | Copied `bin/assets/project.json` and `bin/assets/` inside the build directory |
| Independent game in either mode | The game's own `project.json` and `assets/` |

The launcher copies bundled assets after linking. If only assets changed, refresh the standalone copy with `cmake -E copy_directory assets build-standalone/bin/assets`. Back up personal changes in that copy first. Deleting a build directory also deletes snapshots stored there.

## External projects

Only open and compile trusted projects. CMake scripts and native gameplay modules execute code on your machine. Close any running session for the project before building from the command line.

These commands create a new sibling directory, compile the starter module and launch the editor directly into the game. The new directory must not already exist.

```cmd
build-editor\bin\game_engine.exe --create-project "..\FirstGame"
build-editor\bin\game_engine.exe --build-project "..\FirstGame"
build-editor\bin\game_engine.exe --project "..\FirstGame"
```

On Linux or macOS, use `./build-editor/bin/game_engine` and `../FirstGame`. Both launchers support all three flags. Use the same build of the engine to compile and run a module.

### Edit and rebuild

- Change the gameplay hooks and behavior registrations in the game's `src/game.cpp`. Add behavior classes under `src/behaviors/`. The starter CMake target includes C++ files under `src/`.
- **Open Project** uses the configured module. An uncompiled project opens with an empty game. **Build & Open** compiles first.
- In the editor, **Stop** before using **Build Game**. Resolve any unsaved changes. The session ends, the library unloads and the project lock is released before compilation. **Open Game** returns to the previously saved scene after an in-editor build.
- A failed compilation or module check leaves the previous configuration in place. Use **Open Previous Build** when available or correct the error and **Retry**. A successful build can still fail to load a scene if the game no longer registers a behavior that the scene uses.

### SDK and module contract

The launcher build prepares `build-editor/sdk/`, `bin/build_settings.json` under the build directory and a copy of the starter template. Keep the build tree together. Copying the executable alone omits required libraries and resources.

The [starter target](../templates/game_project/CMakeLists.txt) locates `EngineSDK` and links `EngineSDK::engine_core`. It writes the platform-specific filename to `gameplay-library.txt`. The [starter game](../templates/game_project/src/game.cpp) exports three entry points.

| Entry point | Purpose |
| --- | --- |
| `getGameplayApiVersion` | Check the module's API version before creating a game |
| `createGame` | Construct a game implementing the engine's `GameApp` interface |
| `destroyGame` | Release the game inside the module that created it, before unloading the library |

Use the matching compiler, architecture, build configuration and SDK. The API check cannot establish complete binary compatibility. The graphical builder may validate entry points on a worker thread, so game constructors should avoid UI operations.

For a custom CMake project, set `EngineSDK_DIR` to the absolute path of the engine build's `sdk/cmake` directory. The generated SDK depends on the engine build tree. Refresh the SDK with `cmake --build build-editor --target engine_sdk` after editing public headers. The separate [SDK example](../examples/sdk_game/CMakeLists.txt) illustrates a consumer outside the starter template.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| The sample moves but the starter game does not | Use the arrow keys for `ExampleMove`, check the behavior is attached, and click Scene View after pressing Play. |
| The new sprite is invisible | Give its Transform positive dimensions and check its path relative to `assets/`. |
| An edit disappeared when entering Play | Click **Apply** on edited fields before Play or Save. The Inspector keeps uncommitted values in a draft. |
| A duplicated entity seems missing | The copy shares the original position. Move the selected copy to reveal both. |
| Build Game is disabled | Open an independent CMake project, stop playback and finish pending file dialogs. |
| The project is locked | Close its other launcher or build process. Leave `.game-build/session.lock` in place. |
| A previous module is missing | Use **Build & Open** to rebuild it. See [project format](project-format.md) for release retention. |
| The compiler or generator changed | Configure a fresh engine build folder, then rebuild the game against its SDK. |

The Console accepts `help`, `clear`, `pause` and `resume`. Toggle collider bounds under **View**. Selected colliders appear yellow, overlapping pairs red and other enabled colliders green.
