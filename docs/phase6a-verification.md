# Engine verification checklist

Use a fresh checkout with separate editor and standalone build folders. The [README](../README.md) and [build guide](getting-started.md) include the configure and run commands for each platform. This checklist describes how to test a build. Record results against the exact commit you tested.

## Automated checks

Build the default target to include the tests, loader fixtures, SDK and launcher.

```sh
cmake --build build-editor --parallel 4
ctest --test-dir build-editor -LE integration --output-on-failure
ctest --test-dir build-editor -L integration --output-on-failure
cmake --build build-standalone --parallel 4
ctest --test-dir build-standalone --output-on-failure
```

The gameplay integration test uses a real compiler and a temporary project with spaces in its path. It checks module loading, incremental builds, release retention, compile failures, mismatched APIs and recovery when a module is missing. It runs with single-configuration generators. Check for **Phase6GameplayBuildIntegration** in the output. Failed runs leave the temporary project in the build directory for diagnosis.

Some symlink tests skip when the account cannot create symlinks. Record skips separately. On headless Linux, follow the virtual display and audio setup in [CI](../.github/workflows/ci.yml).

## Manual checks

Use a disposable project for edits and intentional failures.

- [ ] Launch **Open Sample Game**. Focus the viewport, collect a coin and check the score. Pause and resume with F1. Stop and confirm the coin returns.
- [ ] Open `examples/orbit` with **Open Project**. Select Ship, toggle collider bounds and resize the window. Confirm its outline tracks the sprite.
- [ ] In a new project, build the starter module. Attach `ExampleMove` to a visible sprite and save. Check movement with the arrow keys.
- [ ] Duplicate a selected entity, move the copy, save and reopen. Check that editing the copy leaves the original unchanged.
- [ ] Choose **File → New Scene**. Try an existing name and verify the existing file is preserved. Create a new scene and check that the startup scene setting stays unchanged.
- [ ] Use **Save Scene As** with an existing destination. Check Cancel first, then confirm replacement on a disposable file.
- [ ] Rebuild from a different saved scene. Verify Save, Discard and Cancel for unsaved edits. A failed save must keep the session open.
- [ ] Verify build controls are disabled during Play and Pause and for the built-in sample.
- [ ] Test **Build & Open** from recent projects. Introduce a compile error, inspect the output and open the previous build. Correct the error and rebuild.
- [ ] Check that a second launcher cannot open the same project while the first holds its lock.
- [ ] In standalone mode, press F5 and F9. Verify that the original startup scene remains unchanged.

## Before publishing

Check both Linux CI jobs for the candidate commit. Record the operating system, compiler, test results, skips and manual checks in the pull request. Verify rights to redistribute any third-party sample art and audio before packaging a binary. Keep release notes specific to the configurations that passed.
