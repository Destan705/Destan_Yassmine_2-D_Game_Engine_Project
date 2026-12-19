# Independent game projects

An independent project contains `project.json`, `assets/` and, for a C++ gameplay project, `CMakeLists.txt` and `src/`. New projects are created from the packaged starter template. The engine source is not part of the game project.

## Configuration version 1

```json
{
    "version": 1,
    "startupScene": "scenes/main.json",
    "gameplayLibrary": ".game-build/releases/release-2/gameplay.dll"
}
```

| Field | Meaning |
| --- | --- |
| `version` | Required integer, currently 1 |
| `startupScene` | Required path to a JSON scene, relative to `assets/`, inside `scenes/` |
| `gameplayLibrary` | Optional path to a compiled module, relative to the project root; omitted for an uncompiled game |

Absolute paths, directory traversal and paths resolving outside the project are rejected. The startup scene must exist. A configured module must exist when opening normally; building permits a missing previous module so it can be replaced. The builder preserves other JSON fields when publishing a successful build.

## Scene paths

Use **File → New Scene** and enter a name such as `Level 2`. The editor creates `assets/scenes/Level 2.json` without overwriting an existing file. To open that scene at startup, close the project and change `startupScene` to `scenes/Level 2.json` in the root `project.json` file. Keep the other fields intact.

A scene-only example is available in [Orbit](../examples/orbit/project.json). The built-in sample uses a different layout with its configuration at [assets/project.json](../assets/project.json).

## Gameplay and builds

The project uses the matching EngineSDK and a single-configuration CMake toolchain. The `gameplay` target generates a module and `gameplay-library.txt` identifies its filename. The module exports `createGame`, `destroyGame` and `getGameplayApiVersion`. Register custom behaviors in `GameApp::registerBehaviors`.

`.game-build/workspace/` is an incremental compilation cache. `.game-build/releases/` contains the active and previous managed modules; old recognized releases are cleaned after successful publication. A failed build does not change the configuration or active release. `.game-build/session.lock` is an operating-system lock file and should not be deleted. Generated folders are ignored by Git. Legacy build directories and unexpected user files are not automatically removed.

Use **Build & Open** in the project selector or **Build Game** in Edit mode. The editor prompts about unsaved changes before an in-editor build. Choose **Open Game** to resume the saved scene after compilation. The CLI also supports `--create-project`, `--build-project` and `--project` with a directory argument.

Only build and load trusted projects. CMake scripts and gameplay modules execute native code; matching SDK metadata does not provide complete ABI compatibility or sandboxing. Hot reload, live compiler output, cancellation and standalone game export are outside the current scope.
