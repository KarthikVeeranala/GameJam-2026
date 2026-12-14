# Tools, Pre-Event Preparation & AI Assistance Disclosure

> **Compliance Statement:** This document provides an accurate, verifiable record of human creative ownership, pre-event engine preparation, reused third-party assets, and material AI assistance during **Game Jam Hyderabad 2026 (Theme: SMALL BEGINNINGS)**. Complete Git commit history remains preserved across `main` and all feature branches.

---

## 1. Pre-Event Environment Preparation vs. Jam-Window Development

Verified from local Git timestamps (`git log --reverse`):

1. **Pre-Theme Infrastructure & Onboarding (`2026-12-11 02:16 – 19:42 IST`, commits `919c4eb` .. `cd52949`):**
   - Installed Unreal Engine **5.7.4**, Visual Studio 2022 (`MSVC v143`), Windows SDK `10.0.22621.0`, Git, and Git LFS; verified SSD project layout (`C:\GAMEJAM_2026\Projects\JamStarter`).
   - Created a blank generic C++/Blueprint starter project (`JamStarter`) containing only `AJamStarterGameModeBase` (`AGameModeBase` subclass), `Blank_Empty.umap`, Windows DX12/DX11 renderer & `4 GB VRAM` scalability baseline, `.gitignore`/`.gitattributes` LFS config, disabled `AndroidFileServer` (`SecurityToken=` cleared), and team workflow documentation.
   - **Zero** theme-specific gameplay systems, puzzle actors, levels, UI widgets, cinematics, or campaign content existed prior to `dd2ce6a`.
2. **Jam-Window Theme-Driven Development (`2026-12-11 22:25 IST` onward, commits `dd2ce6a` .. release):**
   - All core gameplay (`APropertyBlock`, `UJamRunSubsystem`, `UManipulationComponent`, `AJamPuzzleCharacter`, `APuzzlePressurePlate`, `AMechanicalGateActor`, `AWallStairwellActor`), mathematical validation (`validate_campaign.py`), 8 human-designed chambers (`L_Level00`–`L_Level07`), native UMG menus/HUD/tutorials, audio/limestone presentation, and opening/chapter/ending cinematics were built during the official game jam window.

---

## 2. Human-Led Creative & Engineering Ownership

- **Karthik Veeranala (Solo Developer — Design, Gameplay Architecture, Asset Curation, Integration & v1.1.0 Release Maintenance):**
  - Original game concept, theme interpretation (*"One small action changes an entire linked group and echoes across chambers"*), systemic property rules (`Neutral`, `Red`, `Blue`, `Green`), Resonance Energy economy, and permanent Property Locking rules.
  - Authored and approved all 8 campaign chamber concepts (`L_Level00`–`L_Level07`), direct/optimized puzzle routes, architectural composition (sunlit cut-limestone sanctuaries, cutaway `W`/`S` wall stairwells, border framing), and narrative opening/ending structure (`Nothing begins as something great. And still, we begin.`).
  - Curated and integrated external CC0 / CC BY 4.0 / SIL OFL 1.1 packs (`SK_CapsuleBot`, ambientCG limestone PBR textures, Kenney SFX & Input Prompts, beveled blocks, fonts, and `MayanTemple` monument), ran interactive PIE & visual playtesting, and led the post-jam v1.1.0 stability, UX, performance, Lore Prologue, and release engineering pass.

---

## 3. Material AI Assistance Used

In accordance with Game Jam Hyderabad 2026 disclosure rules, AI coding and visual assistants were used transparently as implementation, analysis, and verification aids under human direction:

| Tool | Role & Material Assistance Provided |
|---|---|
| **Antigravity (Google DeepMind coding agent — Primary)** | Translated Karthik's gameplay specifications and sprint plans into Unreal Engine 5.7.4 C++ (`Core/`, `Player/`, `World/`, `UI/`, `Cinematics/`, `Presentation/`, and Unreal automation tests); built `validate_campaign.py` (state-space BFS solver/validator) and Python Unreal Editor construction/cinematic/procedural-block/tutorial-capture scripts (`Scripts/`); executed builds, automation tests, packaging, and documentation consolidation. Generated internal pre-sprint architectural/icon/prologue concept references (never shipped directly) and generated `T_Bg_SanctuaryVista` sky/valley skyline painted backdrop (`Content/Art/Environment/Textures/`) integrated into `M_Bg_SanctuaryVista`. The shipped Windows icon (`Build/Windows/Application.ico`), `itch.io` storefront cover/banner, sculpted `SM_CarvedStoneBlock_100` puzzle block kit, and `L_LorePrologue` were rendered directly from in-engine UE5 assets and procedural Python mesh/material builders. |
| **ChatGPT (OpenAI)** | Assisted Karthik interactively in brainstorming and structuring the 8-room campaign puzzle specifications (`L_Level00`–`L_Level07`), theme framing, narrative copy, and sprint review prompts prior to implementation. |
| **Codex / Astra & OpenCode (Parallel/Independent Assistants)** | OpenCode acted as an independent read-only technical reviewer checking Unreal API correctness (`REV-001`–`REV-004`) and implemented an intermediate environmental/stonework pass (`dev1/presentation-p1` @ `d711466`) before final integration and polish by Antigravity. |
| **UE Asset Import Scripts** | Assisted with Python Unreal asset import/normalization scripts (`Content/Art/**`, `Content/Audio/**`) before consolidation onto `main`. |

### Shipped Generated Content vs. Sourced Assets
- **Shipped third-party assets:** All fonts, character meshes/animations, PBR stone textures, Poly Pizza temple/ruins meshes, Lucide/Kenney icons, Kenney SFX, and CC BY 4.0 music tracks come from verified human creators listed in [`Docs/Licenses.md`](Licenses.md).
- **Shipped generated media texture:** Only `T_Bg_SanctuaryVista` (the painterly distant sky/valley silhouette backdrop outside the stone colonnade) was image-generated via Antigravity's `image-generator`; all other architectural geometry, carved stone block kits (`SM_CarvedStoneBlock_100`), `L_LorePrologue`, UI frames, in-engine Windows icon/promo renders, tutorial gameplay capture MP4s, and SFX cues are real-time Unreal assets, procedural scripts, gameplay recordings, or third-party licensed works.
