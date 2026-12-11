# Project Status (Shared Team Baseline)

**Last Updated:** `2026-12-11`  
**Repository:** `https://github.com/KarthikVeeranala/GameJam-2026` (**PUBLIC** — read access is public, push access requires collaborator invite)  
**Documentation Policy:** This repository's `README.md`, `AGENTS.md`, and `Docs/` directory are the **shared source of truth** for team-wide decisions, workflow, and collaboration rules. Machine-specific environment logs remain local to each developer's private workspace.

---

## 1. Current Project Architecture

- **Project Type:** Clean, generic hybrid **C++ + Blueprint** Unreal starter project (`JamStarter`) — no theme-specific gameplay implemented yet.
- **Module Structure:** Single runtime module `JamStarter` (`Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`).
- **Target Platform & Scalability Baseline:** Windows PC (`Win64`), tuned for **4 GB VRAM / 16 GB RAM** compatibility via `Config/DefaultEngine.ini` (`r.Streaming.PoolSize=800`, DX12 SM6 + DX11 SM5 fallback, `AndroidFileServer` disabled) and `Config/DefaultDeviceProfiles.ini` (`sg.ShadowQuality=1`, `sg.GlobalIlluminationQuality=1`, `sg.ReflectionQuality=1`, `sg.FoliageQuality=1`, `sg.TextureQuality=2`, `t.MaxFPS=60`).

---

## 2. Unreal Engine Version & Required Toolchain

- **Unreal Engine:** **5.7.4** (`"EngineAssociation": "5.7"`, Changelist `51494982`) — standardized exclusively for both developers.
- **Compiler & Windows SDK:** Visual Studio 2022 (`Game development with C++`, **MSVC `v143`** toolset) + **Windows 10/11 SDK (`10.0.22621.0` or newer)**.
- **Version Control:** Git + **Git LFS** (`git lfs install` required before cloning).
- **Optional Art/Audio Tools:** Blender, Audacity.

---

## 3. Current Gameplay Systems

- **Sprint 1A + 1B Implemented Core (`dev1/sprint1a-core-foundation` `@dd2ce6a` -> `dev1/sprint1b-manipulation`):**
  - Plane-constrained 2.5D character (`AJamPuzzleCharacter`, `UJamCharacterMovementComponent` locked to `Y = 0`, provisional `JumpZVelocity = 500.0f`) and `ARoomCameraActor` (close 2.5D `FollowPlayer` at `Y = 1250 cm` clamped to room bounds + `Tab` `RoomOverview` pull-back & mouse-wheel horizontal panning).
  - Authoritative GameInstance-scoped `UJamRunSubsystem` (persistent `EPuzzleProperty` state across rooms, `ManipulationPoints` starting at `10`, shared `CanChangeGroupProperty` / `TryChangeGroupProperty` debit `1` per group change) and world-local weak-reference `ARoomManager`.
  - Universal reusable `APropertyBlock` (`BP_PropertyBlock`) with `M_PuzzleBlock_Base` (`Color` + emissive `HighlightColor` * `HighlightStrength`), disjoint `6 cm` Blue-only `TopSupportCollider`, `BodyCollider`, `LaserTargetCollider`, `RedTopTrigger` (idempotent single-instance destruction), suspended per-component `IgnoreComponentWhenMoving`, and Option 2 floor-resting edge slide (`350 cm/s`).
  - `UManipulationComponent` (cursor-to-`Y=0` laser aiming, `300 cm` direct range & unobstructed `ECC_Visibility` LOS, lightweight Shipping-compatible `LaserBeamMesh` + `OnLaserBeamUpdated`, `1/2/3` selection, group-wide preview highlights, `LMB` confirmation, `E` platform-supported Green attach with `A/D` horizontal Push/Pull & Red single-instance wall destruction, Overview action lock, and full UMG event/getter API).
  - Dedicated `AJamPuzzleGameMode` (`BP_JamPuzzleGameMode`) preserving `AJamStarterGameModeBase` and `Blank_Empty.umap`; `AJamPuzzlePlayerController` (`BP_JamPuzzlePlayerController`) with `IMC_JamPuzzle` (`A/D`, `Space`, `1/2/3`, `LMB`, `E`, `Tab`, `MouseWheelAxis`) and temporary non-shipping `M` map switch + debug viewport HUD.
  - Developer 1 test maps (`Content/Maps/L_GameplayTest.umap` with overhead LOS baffle & follow/overview camera bounds + `Content/Maps/L_PersistenceTest.umap`) maintained via editor-only `Scripts/setup_sprint1a_assets.py` & `Scripts/setup_sprint1b_assets.py`.
- **Deferred to Sprint 1C+:** Room exit triggers, `R` retry & entry-state snapshots, checkpoints, efficiency rewards, UMG HUD widgets, offline puzzle solver, production Level Builder, and campaign rooms.

---

## 4. Key Repository Files

- `JamStarter.uproject` — Project descriptor (`UE 5.7`, `AndroidFileServer` disabled, `PythonScriptPlugin` enabled for `"TargetAllowList": ["Editor"]` only)
- `Source/JamStarter/` — Runtime gameplay classes (`Core/`, `World/`, `Player/`, `Tests/`) + `JamStarterGameModeBase.h/.cpp`
- `Config/Default*.ini` (`DefaultEngine.ini`, `DefaultDeviceProfiles.ini`, `DefaultInput.ini`, `DefaultGame.ini`, `DefaultEditor.ini`)
- `Content/Core/` (`Input/`, `Materials/`, `Blueprints/`) and `Content/Maps/` (`L_GameplayTest.umap`, `L_PersistenceTest.umap`)
- `Content/Levels/Blank_Empty.umap` (preserved starter level)
- `Scripts/setup_sprint1a_assets.py`, `Scripts/setup_sprint1b_assets.py` — Editor-only Sprint 1A/1B asset & test-gym setup scripts
- `.gitignore`, `.gitattributes`, `README.md`, `AGENTS.md`, `Docs/`

---

## 5. Completed Preparation & Baseline Checks

- Clean UE `5.7.4` C++ + Blueprint `JamStarter` created with hardware-safe scalability defaults.
- C++ compilation (`JamStarterEditor`), Unreal Editor launch, Blueprint subclassing, Enhanced Input loading, Play In Editor (PIE), and Windows (`Win64`) packaging verified on the lead developer's baseline.
- `AndroidFileServer` plugin and network file server disabled in `JamStarter.uproject` and `Config/DefaultEngine.ini` (with the auto-generated `SecurityToken` cleared) for our Windows PC target.
- Git + Git LFS repository initialized and synchronized with shared `README.md`, `AGENTS.md`, and `Docs/`.

---

## 6. Pending Verification & Onboarding Tasks

1. **Interactive Packaged Build Shutdown Check:** Manual `Alt+F4` / window-close test on the packaged `JamStarter.exe` build to confirm clean process exit.
2. **Developer 2 Onboarding & Clean-Clone Gate:**
   - Invite Developer 2 as a GitHub collaborator (public visibility provides read access only, not push access).
   - Confirm exact UE `5.7.4`, VS 2022 (`v143` C++ workload), Windows SDK (`10.0.22621.0`+), Git, and Git LFS (`git lfs install`) on Developer 2's machine.
   - Verify clean clone, LFS asset download (`Blank_Empty.umap`), C++ build, Editor launch, and PIE.

---

## 7. Design Baseline and Current Work (2026-12-11)

Audited `main` at `2f197fe` (add GDD and architecture PDFs), preceded by `aa4cb77` (team workflow), `1cf1122` (AndroidFileServer disabled), `141aabb` (onboarding), `6f4b872` (Git ignores) and `919c4eb` (starter). Repository tree shows no puzzle gameplay classes, room maps beyond Blank_Empty, validator or editor generator. Historical baseline checks above are reported, not rerun in this documentation audit. Developer 2 reportedly cloned, but LFS/build/PIE/push and interactive packaged shutdown remain unverified.

- [Game Design](Game_Design.md) — approved concept; detailed tuning pending.
- [Technical Architecture](Technical_Architecture.md) — proposed runtime contracts and approved human design/offline validation/editor construction approach.
- [Level Design](Level_Design.md) — seven draft room briefs and evidence workflow.
- [Decision History](Decision_History.md) — decisions, sources and open items.
- [GDD PDF](Small_Beginnings_GDD_v0.8.pdf) and [Architecture PDF](Game_Architecture.pdf) — retained snapshots.

| Milestone | Status | Next evidence / owner |
|---|---|---|
| Documentation consolidation | Merged on `main` (`cd52949`) | Historical baseline prior to Sprint 1A |
| A Foundation (Sprint 1A) | Completed & PIE confirmed on `dev1/sprint1a-core-foundation` (`dd2ce6a`) | `8/8` tests pass; `F5` conflict resolved to `M`; interactive PIE confirmed by Karthik |
| B Core interactions (Sprint 1B) | Implemented, verified, & pushed to `main` (final left-pull/speed re-check pending) | **Automated verified:** `JamStarterEditor` (`11.15s`) & `JamStarter Win64 Shipping` (`26.57s`) compile; `JamStarter.Sprint1A` (`8/8`) and `JamStarter.Sprint1B` (`6/6`, including flush-stance left-pull & `B5_FollowCameraAndOverviewLock`) pass; `C:` free `49.79 GB`. **Human PIE:** Core Sprint 1B targeting/camera/overview/red-break/right-push confirmed; fixed flush-stance left-pull bug (`DoesBlockOverlapPlayerCapsule` relative separation check) and slowed `PushPullSpeedScale` (`0.75 -> 0.35`, `~210 cm/s`) awaiting quick PIE re-check. |
| Room recipes + offline validation | Pending | Humans approve recipes; Dev 1 coordinates model, Dev 2 reviews room design and replay |
| Editor construction tooling | Pending | `Scripts/setup_sprint1a_assets.py` and `setup_sprint1b_assets.py` verified editor Python workflow; production Level Builder remains deferred until approved |
| C Vertical slice | Planned (`Sprint 1C` proposal ready) | `ARoomExitActor`, `R` retry + entry snapshots, early package, Developer 2 HUD widgets — awaiting human approval |
| D Expansion | Pending | Rooms 1–3 then 4–7; model/PIE evidence, checkpoint/timing |
| E Release | Pending | Feature lock, Windows package playthrough and clean exit |

**Immediate Next Action:** Human lead (`Karthik`) performs a quick PIE re-check of left `A` Green crate pulling and the slower `210 cm/s` push/pull feel on `Content/Maps/L_GameplayTest.umap`, then reviews and approves the Sprint 1C implementation plan (`ARoomExitActor`, `R` retry + entry snapshot restoration, UMG HUD wiring, and mid-jam packaged smoke build).
