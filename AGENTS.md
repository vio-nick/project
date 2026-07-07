# AGENTS.md

This repository is a C++ course project workspace for a cross-platform GUI
survival shooter game. Follow the team workflow in `team_rule.md`, and keep
project direction, requirements, and local setup details aligned with
`README.md`, `docs/requirements.md`, `docs/environment.md`, and
`docs/dev-log.md`.

## Project Context

- The project is a top-down single-arena survival shooter inspired by
  `Vampire Survivors`, using a time-survival loop with a final boss or final
  survival phase. The expected full demo goal is local two-player survival
  followed by a short PvP phase after the boss.
- The planned architecture is MVVM.
- Prefer Qt 6 Widgets for the GUI. FLTK is only a fallback if Qt setup blocks
  the schedule.
- Use CMake as the build system.
- Prefer `Ninja Multi-Config` for cross-platform Debug/Release builds.
- Use vcpkg for third-party dependencies when dependencies are added.
- Keep Windows and Linux/WSL compatibility in mind.
- Keep the first implementation small enough for the two-week schedule: build a
  complete playable loop before adding extra content or effects.
- Prefer one arena, time-based enemy scaling, pickups/upgrades, and a clear
  victory/failure condition over room generation or map editing.
- Keep multiplayer local/same-screen first. Do not introduce networking unless
  the team explicitly changes scope.
- Suggested source layout, when code is added:

```text
code/
  app/
  common/
  model/
  viewmodel/
  view/
  assets/
  tests/
```

Avoid inventing a larger structure unless the team has agreed on it.

## Local Environment

Before configuring or building, load the local vcpkg/tool environment:

```sh
. scripts/vcpkg-vars.sh
```

Example build commands for later CMake targets:

```sh
cmake -S . -B ../CppFactoryDesign-build -G "Ninja Multi-Config"
cmake --build ../CppFactoryDesign-build --config Debug
cmake --build ../CppFactoryDesign-build --config Release
```

Do not commit local vcpkg repositories, downloaded packages, build directories,
IDE caches, or installed binary tools.

Do not commit machine-specific Qt paths. If Qt is installed outside vcpkg,
document the required local setup in `docs/environment.md` without hardcoding a
developer's absolute path into build files.

## Collaboration Rules

- Treat `dev` as the daily integration branch.
- Treat `main` as the stable/demo branch.
- Create personal work branches from the latest `dev`.
- Do not push unreviewed work directly to `main` or `dev`.
- Keep commits focused on one kind of change.
- Use clear commit messages such as `feat: ...`, `fix: ...`, `docs: ...`,
  `refactor: ...`, or `test: ...`.
- Open PRs against `dev` by default.
- Include what changed, why it changed, how it was verified, and known limits in
  PR descriptions.

## Coding And File Guidelines

- Keep source, resources, tests, and docs grouped by purpose.
- Avoid unnecessary directory restructuring.
- Do not add machine-specific paths, user names, IDE-only dependencies, or
  temporary test files.
- Keep Model, ViewModel, and View responsibilities separate.
- Put core game logic in testable non-UI code whenever possible.
- For cross-platform code, avoid assumptions that only hold on one developer's
  machine.
- Prefer ordinary C++ types in `model/`. Model code should not depend on Qt
  window classes or concrete View classes.
- View code may use Qt types, handle input, and draw the game scene, but should
  not own core gameplay rules.
- ViewModel code exposes read-only state, snapshots, commands, and change
  notifications for the View. User actions should reach Model through
  ViewModel commands.
- Use `common/` only for genuinely shared small types, IDs, command interfaces,
  and snapshots. Do not turn it into a dumping ground.
- Keep `app/` focused on startup, object creation, binding, and lifetime
  management.
- Assets must have a clear source and license. Prefer original, CC0, or
  explicitly education-friendly resources. Track asset source information in
  docs when adding non-original assets.
- Avoid adding network, database, physics engine, or large editor features
  unless the team explicitly chooses to expand the scope.

## Verification Expectations

- After changing build files or source code, at least run the relevant CMake
  configure/build command if targets exist.
- For core behavior changes, add or run a repeatable test or small smoke test
  when practical.
- If a change affects Windows/Linux behavior, document the verified platform and
  any unverified platform in the PR notes.
- For gameplay changes, prefer tests around Model behavior such as movement,
  collision, damage, spawning, difficulty scaling, boss/final-phase transitions,
  PvP transitions, player-vs-player damage, and upgrade effects.
- For GUI changes, verify that the app opens, renders a non-empty scene, handles
  input, and can be closed cleanly.
- Before final delivery, Debug and Release builds should be verified, and at
  least one Windows environment plus one Linux/WSL environment should be
  recorded in `docs/dev-log.md`.

## Documentation Expectations

- Keep `README.md` focused on the current project direction, setup entry point,
  milestones, and next steps.
- Keep detailed feature scope, MVVM responsibilities, asset requirements, and
  acceptance criteria in `docs/requirements.md`.
- Keep environment and Qt setup notes in `docs/environment.md`.
- Update `docs/dev-log.md` after meaningful changes with what changed, how it
  was verified, known limits, and next steps.
- If implementation reality diverges from the plan, update the docs instead of
  leaving stale instructions.

## Agent Notes

- Keep edits scoped to the requested task.
- Read existing docs and scripts before changing project conventions.
- Preserve user changes already present in the working tree.
- Do not commit generated build output or local environment state.
- When adding dependencies, prefer `vcpkg.json` and CMake integration over
  personal machine instructions.
- When the user asks for planning or documentation, keep the plan realistic for
  the two-week schedule and prioritize the playable loop.
