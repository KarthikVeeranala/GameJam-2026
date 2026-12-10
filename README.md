# Game Jam 2026 — Unreal Starter

A small, generic Unreal Engine 5.7.4 C++/Blueprint starter for a game-jam team. This is **not a finished game**. The actual game design and theme-specific content begin only after the event theme and rules are confirmed.

## What is in this repository

- `JamStarter.uproject` — Unreal project descriptor (UE 5.7.4)
- `Source/` — minimal C++ game module and targets
- `Content/Levels/Blank_Empty.umap` — starter level
- `Config/` — project configuration
- `.gitignore` — excludes generated IDE/Unreal files
- `.gitattributes` — tracks Unreal binary assets and common art/audio formats with Git LFS

No packaged builds, generated folders, local paths, credentials, or theme-specific game content are intended to be committed.

## Read before using AI

Understand the task before requesting implementation help. For every task, agree on:

1. What is being built and why the game needs it.
2. Which Unreal systems and files are involved.
3. Who owns each shared asset or level.
4. The smallest manual test that proves it works.

AI can assist with explanation, planning, and implementation, but people own design decisions, integration, and final review.

## Prerequisites

Install the same project version and core tools:

- [Epic Games Launcher / Unreal Engine](https://www.unrealengine.com/download): install **Unreal Engine 5.7.4**.
- [Visual Studio Community 2022](https://visualstudio.microsoft.com/vs/community/): select **Game development with C++**, MSVC v143, a Windows SDK, and Visual Studio Tools for Unreal Engine.
- [Git for Windows](https://git-scm.com/download/win)
- [Git LFS](https://git-lfs.com/): after installing, run `git lfs install`.
- [GitHub Desktop](https://desktop.github.com/) is recommended for new Git users.

Optional tools for assigned work: [Blender](https://www.blender.org/download/) and [Audacity](https://www.audacityteam.org/download/).

## First clean-clone check

1. Confirm you have been added as a repository collaborator and can access this private repository.
2. Run `git lfs install`, then clone the repository to a short path on an SSD where possible.
3. Open `JamStarter.uproject` with UE 5.7.4. Generate project files if prompted.
4. Build the editor target in Visual Studio 2022.
5. Open the starter level in Unreal Editor and check the Output Log for blocking errors.
6. Run Play In Editor (PIE), close it, then confirm the working tree is clean.
7. Report pass/fail, exact error text, and attempted fixes. Do **not** push setup changes during first verification.

## Collaboration rules

- Pull latest work, create a task branch, make a focused change, test it, commit, push, then request review.
- Do not force-push or merge to `main` without team agreement.
- Coordinate ownership of `.umap` maps and `.uasset` Blueprints; they are binary assets and do not merge safely.
- Never commit `Binaries`, `Intermediate`, `Saved`, local caches, packaged builds, tokens, API keys, or credentials.
- The technical lead owns core gameplay architecture and integration. A second developer can safely own bounded UI, level assembly, asset import, audio, simple isolated Blueprints, and testing tasks.

## Current readiness

Previously verified on the lead developer's baseline: C++ compile, Unreal Editor launch, Blueprint/Enhanced Input checks, PIE, Windows packaging, and packaged-build launch. Still pending: a normal interactive packaged-build shutdown check and the second developer's independent clean-clone verification.

## Jam-day start

Read the organizer's rules, theme, submission requirements, and asset-license limits first. Agree on one very small playable loop, break it into owned tasks with manual acceptance tests, and produce a playable build early.
