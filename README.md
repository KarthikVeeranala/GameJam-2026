# SMALL BEGINNINGS

*And still, we begin.*

![Small Beginnings Main Menu](Docs/Screenshots/01_main_menu.png)

| Field | Details |
|---|---|
| **Event** | Game Jam Hyderabad 2026 (Respawn Game Jam 2026) |
| **Theme** | **SMALL BEGINNINGS** — *"Something small sets something bigger in motion."* |
| **Genre** | Atmospheric 2.5D Systemic Architectural Puzzle-Platformer |
| **Engine** | Unreal Engine `5.7.4` (C++ & Native UMG) |
| **Platform** | Windows PC (`Win64`, DirectX 12 SM6 + DX11 SM5 fallback, offline single-player) |
| **Development** | 48-Hour Game Jam (`Dec 11–13, 2026`) |

---

## About the Game

Deep within the sunlit limestone ruins of a forgotten sanctuary, a small experimental automaton awakens with a single resonance emitter. Across **eight interconnected architectural chambers** (`Chambers 00–07`), every choice carries weight: transforming the physical property of **one** block instantly rewrites every linked sibling sharing its symbol—and those consequences echo forward from room to room.

*Small Beginnings* pairs minimalist 2.5D platforming with deterministic systemic puzzle design, limited **Resonance Energy**, permanent matter locking, and quiet narrative cinematics culminating on the outer terrace.

---

## Theme Interpretation: *SMALL BEGINNINGS*

- **Micro-Action, Macro-Consequence:** Changing one small `X`, `△`, or `○` block transforms every unlocked instance of that symbol across the entire chamber—turning distant bridges solid, shattering barriers, or mobilizing distant counterweights.
- **Persistent World State:** Transformed group properties (`Blue`, `Red`, `Green`) do not reset between levels. Solving an early room cheaply can complicate or simplify chambers far ahead.
- **Finite Resonance Energy:** With limited energy and small completion rewards, players must weigh immediate convenience against long-term efficiency.
- **Awakening to Monumental Scale:** Beginning alone inside an empty stone alcove, the tiny prototype's journey opens onto an ancient sunlit citadel overlooking a vast valley.

---

## Gameplay & Core Mechanics

**Core Loop:** Observe symbols and architectural sightlines → Preview group transformations → Spend Resonance Energy (`1 pt` per swap) → Traverse terraces, stairs, and mechanisms → Carry group state and remaining energy into the next chamber.

### Four Matter Properties
| Property | State | Gameplay Behavior |
|---|---|---|
| **Grey** | Neutral | Initial inert state; blocks horizontal movement; not selectable (`1/2/3`). |
| **Red** | Dissolution | Shatters cleanly on deliberate emitter interaction (`[E]`) or top contact. |
| **Blue** | Stability | Solid walkable support surface; ideal for bridges and climbing. |
| **Green** | Mobility | Simulates 2.5D gravity, tips off ledges, stacks, chain-pushes, and slides along floors/ramps when grabbed by physical contact (`[E]` + `[A/D]`). |

### Systemic Layering
- **Linked Symbol Groups (`X`, `△`, `○`):** Visual color represents current property; carved emblem represents immutable identity.
- **Permanent Property Locking:** Designated blocks permanently fuse into their first eligible transformation, forcing thoughtful sequencing.
- **Flush Pressure Plates & Gates:** **Hold** (`Green`-only continuous weight), **Latch** (one-way lock by player or `Green`), and **Timed** (`Green`-only countdown requiring physical exit to rearm), wired with `AND` / `OR` logic to sliding gates and locked stairwells.
- **Cutaway Wall Stairwells (`[W]` / `[S]`):** Step off the `Y=0` gameplay plane into enclosed architectural passages connecting vertical galleries, carrying held `Green` cubes between elevations.
- **Open Chamber Select & Backtracking:** All 8 chambers (`00`–`07`) are open in **Select Chamber** for practice/replay, and players can step back via **Play Previous Chamber** from the Pause Menu or Failure Screen if earlier cross-room state choices need revision.
- **Resonance Energy & Cutscene Controls:** Attempting a Resonance swap with `0` energy presents the Failure Screen with **Retry Chamber** and **Play Previous Chamber**; **Settings** includes a **Play Cutscenes: On / Off** toggle.

---

## Screenshots

### Chamber Exploration, Resonance HUD & Illuminated Mechanisms
![Chamber 03 Live Gameplay](Docs/Screenshots/02_chamber03_gameplay.png)

*Live gameplay inside Chamber 03 (`L_Level03`) showing the Resonance Energy counter, group states, property slots, carved emblem blocks, highlighted Hold pressure plate, and cut-limestone sanctuary framing.*

---

## Controls

| Input | Action |
|---|---|
| `A` / `D` | Move left / right & push/pull grabbed `Green` cubes |
| `Space` | Jump (and advance/skip cinematic dialogue beats) |
| `W` / `S` | Ascend / descend cutaway wall stairwells |
| `Mouse` | Aim hand-origin Resonance laser (`300 cm` range, clear line-of-sight) |
| `1` / `2` / `3` | Select `Red` (Dissolution) / `Blue` (Stability) / `Green` (Mobility) |
| `LMB` | Confirm group transformation (`1 pt`; no-op and preview cost `0`) |
| `E` | Shatter targeted `Red` block or grab/release adjacent `Green` block (`<= 25 cm`) |
| `Tab` | Toggle **Overview Mode** (`Mouse Wheel` pan left/right, `Ctrl + Wheel` or `↑/↓` zoom) |
| `R` | Retry chamber cleanly from entry snapshot |
| `Esc` | Pause menu / Dismiss tutorial / Skip active cinematic |

---

## Download, Installation & Source Build

### Playing the Windows Shipping Build
- **Platform:** Windows 10/11 (64-bit), offline single-player (no internet required).
- **Release Package (`v1.1.0` RC1):** `SmallBeginnings-v1.1.0-Win64.zip` -> extract to any folder and launch **`JamStarter.exe`** (`-dx11` supported for GPUs with limited DirectX 12 SM6 drivers).
- **Pre-Release Fallback Archive (v1.0.1):** Preserved at `SmallBeginnings_Final_Submission/Windows/`.

### Building from Source (`UE 5.7.4` + Git LFS)
1. Install **Unreal Engine 5.7.4**, **Visual Studio 2022** (*Game development with C++*, MSVC `v143`, Windows SDK `10.0.22621.0`+), and **Git LFS**.
2. Clone with LFS enabled:
   ```powershell
   git lfs install
   git clone https://github.com/KarthikVeeranala/GameJam-2026.git
   cd GameJam-2026
   git lfs pull
   ```
3. Generate Visual Studio project files from `JamStarter.uproject`, build **`JamStarterEditor` (`Win64` / `Development Editor`)**, and open `JamStarter.uproject` in Unreal Engine `5.7.4`.
4. To package Windows Shipping via CLI or verify tests/math models, see [`Docs/UE5_7_4_Setup_Guide.md`](Docs/UE5_7_4_Setup_Guide.md) and [`Docs/Technical_Overview.md`](Docs/Technical_Overview.md).

---

## Technical Architecture & Documentation

- **`Source/JamStarter/` (C++ Gameplay, UI & Presentation):**
  - `Core/`: `UJamRunSubsystem` (persistent groups, Resonance Energy, campaign progression, tutorials) & `UJamAudioSubsystem`.
  - `World/`: `APropertyBlock`, `ARoomManager` (in-place `FBlockEntrySnapshot` restore), `APuzzlePressurePlate`, `AMechanicalGateActor`, `UJamMechanismReceiverComponent`, `AWallStairwellActor`, `ARoomCameraActor`, `ARoomExitActor`, `ARoomHazardVolume`.
  - `Player/`: `AJamPuzzleCharacter`, `UJamCharacterMovementComponent` (`Y=0` plane lock + collision tuning), `UManipulationComponent` (`EManipulationLockReason` bitmask), `AJamPuzzlePlayerController`.
  - `Presentation/` & `Cinematics/`: `UJamPresentationSubsystem`, `UJamPresentationWorldSubsystem`, `UJamMusicSubsystem`, `UJamCinematicSubsystem`, `JamStonework` / `JamChamberArt`, `UJamSaveGame`.
  - `UI/`: Pure C++-driven native `UUserWidget` hierarchy (`UJamMainMenuWidget`, `UJamGameHUDWidget`, `UJamTutorialModalWidget`, `UJamSelectChamberWidget`, `UJamSettingsWidget`, `UJamCreditsWidget`, `UJamCinematicOverlayWidget`).
- **Mathematical Validation & Level Construction (`Scripts/` & `Campaign/`):**
  - `Scripts/validate_campaign.py` runs state-space search over `Campaign/L_Level00.json`–`L_Level07.json` (`0` errors across all 8 chambers).
  - `Scripts/build_campaign_levels.py` deterministically constructs geometry and actors in Unreal Editor from validated recipes.
  - `38 / 38` runnable Unreal automation tests pass under `-NullRHI` (`52` total registered, `0` failures) and `27 / 27` runnable tests pass rendered (`0` failures).

**Detailed Docs:** [`Docs/Technical_Overview.md`](Docs/Technical_Overview.md) · [`Docs/Technical_Architecture.md`](Docs/Technical_Architecture.md) · [`Docs/Game_Design.md`](Docs/Game_Design.md) · [`Docs/Level_Design.md`](Docs/Level_Design.md) · [`Docs/Submission_Facts.md`](Docs/Submission_Facts.md) · [`Docs/Project_Status.md`](Docs/Project_Status.md)

---

## Developers, AI Assistance & Credits

- **Karthik Veeranala (Lead Developer):** Game design, theme concept, core mechanics, puzzle/campaign design (`L_Level00`–`L_Level07`), technical architecture, Unreal integration, manual playtesting, and post-jam `v1.1.0` engineering & Windows packaging.
- **Developer 2 (Game Jam Collaborator):** Initial environment/UI/audio/character asset curation (`dev2/asset-gathering`) during Respawn Game Jam 2026.
- **AI Assistance Disclosure:** Built with human-led game design and creative ownership assisted by **Antigravity** (UE C++/UMG implementation, BFS validator, UE Python builders/cinematics, testing, and `T_Bg_SanctuaryVista` skyline texture via `image-generator` / Nano Banana), **ChatGPT** (puzzle design structuring & prose), and **OpenCode/Codex** (code review & intermediate stonework groundwork). See [`Docs/AI_Assistance.md`](Docs/AI_Assistance.md).
- **Third-Party Credits & Licenses:**
  - *Moonlight*, *Reverie*, *Solace* — Scott Buckley (**CC BY 4.0**)
  - *River Flute* — Kevin MacLeod (**CC BY 4.0**, trimmed seamless loop)
  - *RobotExpressive* (`SK_CapsuleBot`) & *Modular Ruins / Columns / Arch* — Quaternius (**CC0 1.0**)
  - *Temple of Prophecy* (Duncan Anderson, **CC BY 4.0**), *Greek Temple* (Alexandre Thomas / Ashtom, **CC BY 4.0**), *Mayan Temple* (Steve Atkins, **CC BY 4.0**)
  - PBR Stone Textures — ambientCG (**CC0 1.0**) · Input Prompts & SFX — Kenney (**CC0 1.0**) · UI Icons — Lucide (**ISC**) · Fonts — Cormorant Garamond, Space Grotesk, Inter (**SIL OFL 1.1**).
  - Full attribution table: [`Docs/Licenses.md`](Docs/Licenses.md).

---

## Known Limitations

- Internal UE project/module target remains named `JamStarter` to preserve serialized `.uasset` and `.umap` references, while all runtime UI, window titles, and Windows application metadata present **Small Beginnings (`v1.1.0`)**.
- Automated visual/capture tests only run in rendered Unreal contexts (`27 / 27` pass rendered; `-NullRHI` executes `38 / 38` non-render tests out of `52` total registered, `0` failures).
