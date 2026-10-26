# Build and regression tests

The game and regression project target Visual Studio 2022's **v143** C++ toolset.
Build `Enter_The_Gungeon_Imitation.slnx` in Debug/x64, or build the `.vcxproj`
directly with MSBuild. Use the game project directory as the working directory
so the existing PNG assets can be found.

SDL locations are configured in `Enter_The_Gungeon_Imitation/SDL.props`.
The defaults preserve this machine's existing installation paths. Override
`SDL2Root`, `SDL2ImageRoot`, and `SDL2TtfRoot` through environment variables,
MSBuild `/p:` arguments, or a local property sheet on another machine.
The SDL runtime DLLs and their dependencies must be on PATH or beside the EXE.

Font loading first checks `assets/fonts/main.ttf`, `fonts/main.ttf`, then
`main.ttf` in the working directory. On Windows it falls back to Consolas
under the `WINDIR` environment variable.

Run the headless regression suite from the repository root:

```powershell
./tests/Run-RegressionTests.ps1
```

If the installed Visual Studio PDB tools report `LNK1101: MSPDB140.DLL`, use:

```powershell
./tests/Run-RegressionTests.ps1 -NoPdb
```

The optional `NoPdb.props` disables linker PDB generation for validation; it
does not repair the local Visual Studio installation. It can also be applied
to the game build with `/p:ForceImportBeforeCppTargets=<absolute-path-to-tests/NoPdb.props>`.
Normal project builds retain their debugger settings.

The suite covers restart state, player resources, boss and bullet initialization,
texture cache sharing and ownership, normal/explosive/piercing collisions,
blank timing, wall/pit collision geometry, a gameplay render, room progression,
boss death, ending, replay, and repeated cleanup. Generated validation binaries
are kept under the ignored `artifacts/` directory.

During gameplay, press the backtick/grave key (below Esc on a typical keyboard)
to pause or resume for captures. The scene stays unobstructed. Gameplay time,
including reloads, rolls, bullet lifetime and render animations, freezes while
paused; the window continues processing events. Repeated keydown events are
ignored. The regression suite also covers pause/resume and timer preservation.
