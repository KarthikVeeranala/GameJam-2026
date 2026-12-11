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

- **Sprint 1A Core Foundation (`dev1/sprint1a-core-foundation`):**
  - Plane-constrained 2.5D character (`AJamPuzzleCharacter`, `UJamCharacterMovementComponent` locked to `Y = 0`, provisional `JumpZVelocity = 500.0f`) and `ARoomCameraActor` (`+Y` facing `-Y`, `Yaw = -90`).
  - Authoritative GameInstance-scoped `UJamRunSubsystem` (persistent `EPuzzleProperty` state across rooms for `EPuzzleGroup::X`, `Triangle`, `Circle` and prototype point tracking) and world-local weak-reference `ARoomManager`.
  - Universal reusable `APropertyBlock` (`BP_PropertyBlock`) with `M_PuzzleBlock_Base`, disjoint `6 cm` Blue-only `TopSupportCollider`, `BodyCollider`, `LaserTargetCollider`, `RedTopTrigger` (idempotent single-instance destruction), suspended per-component `IgnoreComponentWhenMoving` fall-through, and floor-resting non-Blue Option 2 deterministic edge slide (`350 cm/s`).
  - Dedicated `AJamPuzzleGameMode` (`BP_JamPuzzleGameMode`) preserving `AJamStarterGameModeBase` and `Blank_Empty.umap`; `AJamPuzzlePlayerController` (`BP_JamPuzzlePlayerController`) with `IMC_JamPuzzle` (`A`/`D`, `SpaceBar`) and non-shipping `#if !UE_BUILD_SHIPPING` debug shortcuts (`1/2/3`, `Tab`, `M`) and viewport debug overlay.
  - Sprint 1A Developer 1 test maps: `Content/Maps/L_GameplayTest.umap` and `Content/Maps/L_PersistenceTest.umap` generated deterministically via editor-only `Scripts/setup_sprint1a_assets.py`.
- **Deferred to Sprint 1B+:** Cursor/laser targeting, manipulation previews/cancellations, `IPuzzleInteractable` / `UManipulationComponent`, Green block grab/reposition, full economy UI, checkpoints/snapshot restoration, offline solver, production Level Builder, and campaign rooms.

---

## 4. Key Repository Files

- `JamStarter.uproject` — Project descriptor (`UE 5.7`, `AndroidFileServer` disabled, `PythonScriptPlugin` enabled for `"TargetAllowList": ["Editor"]` only)
- `Source/JamStarter/` — Runtime gameplay classes (`Core/`, `World/`, `Player/`, `Tests/`) + `JamStarterGameModeBase.h/.cpp`
- `Config/Default*.ini` (`DefaultEngine.ini`, `DefaultDeviceProfiles.ini`, `DefaultInput.ini`, `DefaultGame.ini`, `DefaultEditor.ini`)
- `Content/Core/` (`Input/`, `Materials/`, `Blueprints/`) and `Content/Maps/` (`L_GameplayTest.umap`, `L_PersistenceTest.umap`)
- `Content/Levels/Blank_Empty.umap` (preserved starter level)
- `Scripts/setup_sprint1a_assets.py` — Editor-only non-destructive Sprint 1A asset and test-map generator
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
| A Foundation (Sprint 1A) | Implemented on `dev1/sprint1a-core-foundation`; **Interactive PIE Pending** | **Automated verified:** `JamStarterEditor` & `JamStarter Win64 Shipping` (`24.38s`) compile; `JamStarter.Sprint1A` **8/8** tests pass (including `PIE_GeneratedMapsAndBidirectionalTravel` across `L_GameplayTest` <-> `L_PersistenceTest`); all 11 Sprint 1A assets reopen cleanly (`C:` free `49.44 GB`). **Pending:** Karthik interactive PIE playtest on `L_GameplayTest`/`L_PersistenceTest` & final review before merge to `main`. |
| B Core interactions | Pending | Dev 1 implements laser targeting, preview/cancel, Green swept grab, full Red wall/top rules, and transaction HUD events after Sprint 1A PIE sign-off |
| Room recipes + offline validation | Pending | Humans approve recipes; Dev 1 coordinates model, Dev 2 reviews room design and replay |
| Editor construction tooling | Pending | `Scripts/setup_sprint1a_assets.py` proved UE 5.7.4 editor Python feasibility; production Level Builder remains deferred until approved |
| C Vertical slice | Pending | One complete room, transition, retry, early package |
| D Expansion | Pending | Rooms 1–3 then 4–7; model/PIE evidence, checkpoint/timing |
| E Release | Pending | Feature lock, Windows package playthrough and clean exit |

**Immediate Next Action:** Human lead (`Karthik`) executes the interactive PIE playtest in Unreal Editor (`Content/Maps/L_GameplayTest.umap` and `Content/Maps/L_PersistenceTest.umap`) using the Sprint 1A step-by-step playtest guide before approving merge of `dev1/sprint1a-core-foundation` into `main` or opening Sprint 1B. Do not mark interactive PIE or final Sprint 1A review as passed until human verification is completed.
