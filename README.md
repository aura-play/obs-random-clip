# Aura Clip Trigger

Aura Clip Trigger is an OBS plugin that turns a local folder of clips into a one-key live-stream moment.

Current MVP scope:

```text
One clip folder
One managed Aura Media Source
Always on top test playback
OBS Tools dialog
Windows 10 / 11 and macOS 12.0+
OBS Studio 31+
```

## Documentation

- [MVP product spec](docs/MVP.md)
- [MVP technical plan](docs/mvp_tech.md)
- [Build, run, and package guide](docs/build-run-package.md)

## Local Build

macOS:

```bash
cmake -S . --preset macos
cmake --build --preset macos
scripts/run-macos-local
```

Windows:

```powershell
cmake -S . --preset windows-x64
cmake --build --preset windows-x64
```

See [docs/build-run-package.md](docs/build-run-package.md) for install, run, package, and troubleshooting steps.
