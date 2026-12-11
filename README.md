# Game Jam 2026 — Unreal Starter (`JamStarter`)

A clean, generic **Unreal Engine 5.7.4** C++/Blueprint starter project for our 2-person game jam team. This is **not a finished game**. The Small Beginnings design baseline is documented; theme-specific implementation must follow the official event theme and rules.

---

## Repository Visibility & Access

- **URL:** `https://github.com/KarthikVeeranala/GameJam-2026`
- **Current Visibility:** **PUBLIC** (intentional for teammate onboarding).
- **Important:** Public **read** access does **not** grant **push** permissions. Developer 2 must still be invited as a repository collaborator (*Settings → Collaborators → Add people*) before pushing branches.

---

## Documentation Source of Truth

- **Shared Team Source of Truth:** This repository's [README.md](README.md), [AGENTS.md](AGENTS.md), and [Docs/](Docs/) directory are the authoritative source of truth for team-wide decisions, workflow, asset rules, and collaboration boundaries.
- Machine-specific readiness logs and private AI review histories remain local to each developer's personal workspace outside Git.

### Shared Documentation Index
- [AGENTS.md](AGENTS.md) — Shared rules for both developers' AI agents
- [Docs/Project_Status.md](Docs/Project_Status.md) — Current baseline, verified checks, and pending onboarding items
- [Docs/UE5_7_4_Setup_Guide.md](Docs/UE5_7_4_Setup_Guide.md) — Engine baseline, project configuration, and packaging commands
- [Docs/Developer2_Unreal_Quickstart.md](Docs/Developer2_Unreal_Quickstart.md) — Beginner-friendly UE 5.7.4 workflow (importing, materials, UMG, audio)
- [Docs/Git_Workflow.md](Docs/Git_Workflow.md) — Git, Git LFS, branch strategy, and binary asset isolation
- [Docs/AI_Collaboration_Protocol.md](Docs/AI_Collaboration_Protocol.md) — Pre-implementation explanation gate and AI collaboration rules
- [Docs/Game_Jam_48h_Workflow.md](Docs/Game_Jam_48h_Workflow.md) — 48-hour jam production timeline and testing checklist
- [Docs/Game_Design.md](Docs/Game_Design.md) — Living gameplay rules and scope
- [Docs/Technical_Architecture.md](Docs/Technical_Architecture.md) — Proposed runtime architecture, offline validation and editor-time construction
- [Docs/Level_Design.md](Docs/Level_Design.md) — Human-authored room briefs and validation evidence
- [Docs/Decision_History.md](Docs/Decision_History.md) — Decision provenance and open questions
- [GDD v0.8 PDF](Docs/Small_Beginnings_GDD_v0.8.pdf) and [Architecture v0.1 PDF](Docs/Game_Architecture.pdf) — historical design snapshots; living Markdown owns current project specifics
- [Docs/Game_Design_Template.md](Docs/Game_Design_Template.md) — Generic blank template (reference only; do not create another project-specific GDD)
- [Docs/Asset_Sources.md](Docs/Asset_Sources.md) — Curated CC0/Fab/Royalty-free 3D, audio, UI, and VFX sources
- [Docs/Licenses.md](Docs/Licenses.md) — License reference and jam attribution log

---

## What Is in This Repository

- `JamStarter.uproject` — Unreal project descriptor (**UE 5.7.4**, `JamStarter` Runtime module, `AndroidFileServer` disabled for Windows PC target)
- `Source/` — Minimal C++ module (`Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`) and `AJamStarterGameModeBase`
- `Content/Levels/Blank_Empty.umap` — Starter level (tracked via Git LFS)
- `Config/` — Project settings tuned for Windows PC (DX12 SM6 + DX11 SM5 fallback, Enhanced Input defaults, `4 GB VRAM` scalability baseline)
- `.gitignore` — Excludes generated IDE/Unreal folders (`Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `Build/`, etc.)
- `.gitattributes` — Tracks `.uasset`, `.umap`, and art/audio binaries via Git LFS

No packaged builds, generated folders, credentials, or theme-specific gameplay are committed; historical PDF references may contain machine-specific paths, while local logs remain outside Git.

---

## Read Before Using AI

Understand every task before requesting implementation help. For major tasks, agree on:

1. **What** is being built and **why** the game needs it.
2. **How** it works technically in UE 5.7.4.
3. **Which** Unreal systems, files, and dependencies are involved.
4. **Who** owns each shared asset or level.
5. **The manual acceptance test** that proves it works.

AI can assist with explanation, planning, and implementation, but humans own design decisions, integration, and final review. See [AGENTS.md](AGENTS.md) and [Docs/AI_Collaboration_Protocol.md](Docs/AI_Collaboration_Protocol.md).

---

## Required Software & Exact Engine Version

Install the **exact** project version and required toolchain:

- [Epic Games Launcher / Unreal Engine](https://www.unrealengine.com/download): **Unreal Engine 5.7.4** (must match `5.7.4`; do not use `5.6.x`)
- [Visual Studio 2022](https://visualstudio.microsoft.com/vs/community/): **Game development with C++** workload (**MSVC `v143`** toolset), **Windows 10/11 SDK (`10.0.22621.0` or newer)**, and Visual Studio Tools for Unreal Engine
- [Git for Windows](https://git-scm.com/download/win)
- [Git LFS](https://git-lfs.com/): run `git lfs install` once after installing
- [GitHub Desktop](https://desktop.github.com/) (optional, recommended if you prefer a visual Git client)
- Optional creative tools for assigned tasks: [Blender](https://www.blender.org/download/) and [Audacity](https://www.audacityteam.org/download/)

---

## Clone, Compile & First Clean-Clone Check

1. Confirm you have been invited and accepted collaborator access to `KarthikVeeranala/GameJam-2026`.
2. Enable Git LFS once on your machine and clone to a short SSD path:
   ```powershell
   git lfs install
   git clone https://github.com/KarthikVeeranala/GameJam-2026.git
   cd GameJam-2026
   git lfs ls-files
   ```
   Confirm `Content/Levels/Blank_Empty.umap` appears in `git lfs ls-files` and is downloaded as a real `.umap` file (~51 KB), not a ~130-byte text pointer.
3. Right-click `JamStarter.uproject` → **Generate Visual Studio project files** (or open directly in **UE 5.7.4** if prompted to build modules).
4. Open the generated `.sln` in **Visual Studio 2022**, select **Development Editor** / **Win64**, and build the `JamStarterEditor` target.
5. Open `JamStarter.uproject` in Unreal Editor `5.7.4`, confirm `Blank_Empty` loads cleanly, and check **Window → Output Log** for blocking errors.
6. Press **Play (`Alt + P`)** to test Play In Editor (PIE), stop PIE (`Esc`), close the Editor, and run `git status` to confirm the working tree is clean.
7. Report pass/fail, exact error text, and any steps taken. Do **not** push setup changes during initial verification.

---

## Developer Responsibilities & File Ownership

| Developer | Assigned Scope | Owned Folders & Files |
|---|---|---|
| **Developer 1 (Karthik — Lead)** | Core gameplay architecture, technical decisions, C++ systems, Enhanced Input, AI, integration, Windows packaging | `Source/**`, `Config/**`, `*.uproject`, `Content/Core/**`, `Content/Maps/L_GameplayTest.umap` |
| **Developer 2 (Teammate)** | UI (UMG), main level assembly, 3D/texture asset imports, audio, assigned supporting Blueprints, QA | `Content/UI/**`, `Content/Maps/**` (main playable maps), `Content/Art/**`, `Content/Audio/**` |

### Collaboration Rules

- Pull latest work, create a task-specific branch (`dev1/<feature>` or `dev2/<feature>`), test manually, commit, push, then coordinate review/merge.
- Do not force-push or merge to `main` without team agreement.
- Coordinate before editing shared `.umap` maps or `.uasset` Blueprints; Unreal binary assets cannot be merged by Git.
- Save All (`Ctrl + Shift + S`) and close Unreal Editor before committing, and run **Fix Up Redirectors in Folder** after moving/renaming assets.
- Never commit `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `Build/`, packaged builds, raw asset archives, tokens, or credentials.

---

## Current Readiness

- **Completed:** Clean UE `5.7.4` starter setup, C++ compilation (`JamStarterEditor`), DX12 Editor launch, Blueprint subclass + Enhanced Input + PIE verification, Windows (`Win64`) packaging verification, `AndroidFileServer` disabled for Windows PC, and Git/Git LFS repository synchronization.
- **Pending Verification:** Normal interactive packaged-build shutdown test (`Alt+F4` / window close) and Developer 2's independent clean-clone verification.

---

## Jam-Day Start

Read the organizer's rules, theme, submission requirements, and asset-license limits first. Confirm theme fit and the playable loop in [Docs/Game_Design.md](Docs/Game_Design.md), log every external asset in [Docs/Licenses.md](Docs/Licenses.md), break work into owned tasks with manual acceptance tests, and verify a packaged Windows build early.
