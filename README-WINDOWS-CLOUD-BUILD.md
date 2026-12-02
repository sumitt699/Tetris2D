# Build the Windows EXE from a Mac

GitHub Actions compiles this C + raylib project on a hosted Windows runner. You do not need a Windows PC to build it.

1. Push the complete project contents to the `main` branch of `sumitt699/Tetris2D`.
2. Open the repository's **Actions** tab.
3. Select **Build Windows EXE**, then click **Run workflow** (a push to `main` affecting source/CMake/workflow also triggers it).
4. When the run succeeds, open it and download the `Tetris2D-Windows-x64` artifact.
5. Extract the artifact ZIP to get `Tetris2D.exe`.

The EXE is for 64-bit Windows and cannot run natively on macOS.
