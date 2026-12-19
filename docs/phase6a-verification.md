# Phase 6A verification

## Automated tests

Build the engine with tests and the SDK before running CTest. The regression suite includes original engine/editor tests, project configuration and creation, dynamic module fixtures, process execution, project preferences, project locking, session startup and editor build actions.

```cmd
cmake --build build-mingw
ctest --test-dir build-mingw -LE integration --output-on-failure
ctest --test-dir build-mingw -L integration --output-on-failure
```

Use your actual build directory. The integration test runs the real launcher, CMake and compiler, with an isolated project containing spaces in its path. It tests creation, incremental compilation, module loading, retention, failed compilation, API mismatch and recovery from a missing active DLL. It is registered only for single-config engine builds. Failed runs leave the temporary project under the build directory for diagnosis. The graphical workflow still requires manual verification.

For a separate standalone build use `-DENGINE_EDITOR=OFF` and the same compatible toolchain. On headless Linux, use the existing CI virtual display and audio settings. Some symlink tests skip on platforms without permission to create symlinks.

## Manual workflow

- [ ] Create a fresh project from the selector, then open it before compiling.
- [ ] Build & Open from both the path field and recent projects.
- [ ] Attach ExampleMove, save a scene and play it.
- [ ] Change behavior code, build inside the editor and confirm the new code is used.
- [ ] Open a different saved scene, build and confirm it reopens.
- [ ] Verify Save, Discard and Cancel; a failed save must not start compilation.
- [ ] Verify build controls are disabled in Play/Pause and for the built-in sample.
- [ ] Introduce a compile error, copy the output, open the prior release and retry after fixing it.
- [ ] Close the build window during compilation and confirm safe completion.
- [ ] Verify project locking from a second process.
- [ ] Verify the built-in coin sample still plays.

## Verification record

| Environment | Regression tests | Compilation integration | Manual editor workflow |
| --- | --- | --- | --- |
| Windows / MinGW | Pending | Pending | Pending |
| macOS | Pending | Pending | Pending |
| Linux CI, editor ON/OFF | Pending | Pending | Not automated |

Do not mark the milestone complete until these results have been recorded. Create, browse, rename, duplicate and delete scenes directly in the editor are planned for Phase 6E; they are not part of Phase 6A verification.
