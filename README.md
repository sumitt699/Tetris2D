# Tetris 2D — Neon Arcade

A small cross-platform Tetris-style game written in C with raylib. The game uses procedural shapes and drawing only; no external image/audio assets are required.

## Features
- 10 x 20 playfield and all seven tetromino shapes
- Move, rotate, soft drop, hard drop, and hold
- Ghost piece, next-piece preview, 7-bag randomizer
- Line clearing, score, levels, increasing fall speed
- Pause, game over, restart, resizable window
- Dark neon arcade interface

## Controls
- Left / Right: move
- Up or X: rotate clockwise
- Z: rotate counter-clockwise
- Down: soft drop
- Space: hard drop
- C or Left Shift: hold piece
- P: pause / resume
- R: restart after game over
- Enter: start

## macOS
Install raylib, CMake, and pkg-config. With MacPorts, ensure pkg-config finds raylib at `/opt/local`.

```sh
./build-scripts/build-macos.sh
./build/Tetris2D
```

## Windows
The GitHub Actions workflow builds a 64-bit Windows executable on a hosted Windows runner. Open **Actions** > **Build Windows EXE** > **Run workflow**, then download the `Tetris2D-Windows-x64` artifact from the successful run.

You can also build locally with CMake and vcpkg using the `x64-windows-static` triplet.
