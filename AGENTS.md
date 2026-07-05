# Repository Guidelines

## Project Structure & Module Organization

This repository builds the Aura Clip Trigger OBS plugin. Core C++ sources live in `src/`: `core/` holds clip selection and playback state, `obs/` wraps OBS scene/media source APIs, `storage/` persists configuration and history, and `ui/` contains the Qt dialog and status presentation. `data/locale/` stores plugin locale files. Product and implementation notes are in `docs/`, with `docs/MVP.md` as the MVP source of truth. Build and packaging automation lives in `cmake/`, `buildspec.json`, `CMakePresets.json`, `.github/`, and `scripts/`. Treat `build_macos/`, `build_x64/`, `.deps/`, and `release/` as generated local output.

## Build, Test, and Development Commands

macOS:

```bash
cmake -S . --preset macos
cmake --build --preset macos
scripts/run-macos-local
scripts/run-macos-local --build
```

`scripts/run-macos-local` installs the local macOS plugin bundle and restarts OBS so the plugin is reloaded. If OBS does not quit cleanly, resolve the OBS prompt manually and rerun the script.

Windows:

```powershell
cmake -S . --preset windows-x64
cmake --build --preset windows-x64
```

Use `cmake --install build_macos --config RelWithDebInfo --prefix "$PWD/release/RelWithDebInfo"` for macOS packaging output. See `docs/build-run-package.md` for platform prerequisites and OBS install paths.

## Coding Style & Naming Conventions

The plugin uses C++17 with Qt Widgets and OBS frontend APIs. Follow the existing file split: public declarations in `.hpp`, implementation in `.cpp`, and narrow adapters for OBS-specific behavior. Use snake_case for filenames and most C++ identifiers already present in the repo. Format C/C++ with clang-format 16+ using `.clang-format`; CI currently installs clang-format 19. Format CMake with gersemi using `.gersemirc`.

```bash
./build-aux/run-clang-format --check src/plugin-main.cpp
./build-aux/run-gersemi --check CMakeLists.txt
```

## Testing Guidelines

There is no first-party test suite yet. For now, verify by building and loading the plugin in OBS 31+, then exercise `OBS -> Tools -> Aura Clip Trigger`: select a clip folder, keep `Scene placement = Always on top`, and run `Test random clip`. For logic-heavy changes, add focused tests when a test target is introduced, and keep manual OBS verification notes in the PR.

On macOS, OBS logs live in `~/Library/Application Support/obs-studio/logs`. To inspect the latest plugin load status:

```bash
latest_log="$(ls -t "$HOME/Library/Application Support/obs-studio/logs"/*.txt | head -1)"
echo "$latest_log"
grep -n "aura-clip-trigger\\|Aura Clip Trigger\\|not loaded\\|Symbol not found" "$latest_log"
```

Successful loading should include `[aura-clip-trigger] plugin loaded successfully`. If the menu entry is missing, inspect the latest log before changing UI registration code.

## Commit & Pull Request Guidelines

Use Conventional Commit-style subjects such as `feat: add scene placement mode` or `fix: preserve recent clip history`. Keep PRs scoped, describe the user-visible behavior, list build/manual verification, and include screenshots or screen recordings for UI changes. Link relevant issues or MVP sections when changing product behavior.

## Agent-Specific Instructions

Keep MVP language aligned with `docs/MVP.md`: Windows 10/11 and macOS 12.0+ are in scope, OBS owns hotkey binding, and the plugin manages the Aura media source in the current Program/live scene. Do not reintroduce user-managed Media Source setup unless the product spec changes.
