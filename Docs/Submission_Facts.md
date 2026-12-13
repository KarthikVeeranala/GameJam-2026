# Small Beginnings — Submission Document Facts Handoff

> Factual engineering & submission reference prepared for the **Game Jam Hyderabad 2026** (Respawn Game Jam) submission document (`2026-12-13`).

---

## 1. Team & Game Metadata

- **Game Title:** *Small Beginnings*
- **Tagline:** *And still, we begin.*
- **Event & Theme:** Game Jam Hyderabad 2026 (`Respawn Game Jam 2026`) — **SMALL BEGINNINGS**
- **Genre:** Atmospheric 2.5D Systemic Architectural Puzzle-Platformer
- **Platform:** Windows PC (`Win64`, DirectX 12 SM6 + DirectX 11 SM5 fallback)
- **Engine:** Unreal Engine `5.7.4`
- **Confirmed Solo Developer:**
  - **Karthik Veeranala:** Solo developer — game direction, core concept & systemic rules, puzzle/campaign design (`L_Level00`–`L_Level07`), external asset curation & integration, C++ architecture coordination, manual PIE playtesting, and Windows packaging.

---

## 2. Final Build, Package & Repository Status

- **Repository:** `https://github.com/KarthikVeeranala/GameJam-2026`
- **Branch / Tag:** `main` (`v1.0-gamejam-2026`)
- **Final Package Directory:** `C:\GAMEJAM_2026\Builds\SmallBeginnings_Final_Submission\Windows`
- **Final Executable:** `C:\GAMEJAM_2026\Builds\SmallBeginnings_Final_Submission\Windows\JamStarter.exe` (launches `Small Beginnings` Shipping binary `JamStarter\Binaries\Win64\JamStarter-Win64-Shipping.exe`)
- **Designated Fallback Package (Preserved):** `C:\GAMEJAM_2026\Builds\SmallBeginnings_Final_Shipping\Windows`
- **Prerequisites:** Windows 10/11 64-bit, DirectX 12/11 GPU (~4 GB VRAM tested; RTX 3050 baseline), VC++ x64 redistributable bundled under `Engine\Extras\Redist\en-us\vc_redist.x64.exe`.
- **Input Devices:** Keyboard and Mouse.
- **Internet Requirements:** None (`100%` offline single-player packaged executable).
- **Playable Scope:** Main Menu (`L_MainMenu`), 8 linked puzzle chambers (`L_Level00`–`L_Level07`), Opening Awakening Cinematic + Chapter Intro overlays + Gameplay Video Tutorials + Ending Sanctuary Panorama & Summary/Credits (`L_EndingTerrace`).

---

## 3. Core Implemented Mechanics & Controls

- **Matter Property System:** All puzzle blocks share one universal C++ actor (`APropertyBlock`) switching dynamically across `Neutral` (Grey), `Red` (Dissolution), `Blue` (Stability), and `Green` (Mobility).
- **Linked Groups & Persistence:** Every block belongs permanently to `X`, `△` (`Triangle`), or `○` (`Circle`). Changing any targeted block transforms every unlocked member of that symbol group in the chamber and persists across subsequent chambers via `UJamRunSubsystem`.
- **Resonance Energy & Locking:** Runs start at `10` Resonance Energy (`1 pt` per confirmed group change; `+1 pt` completion bonus in Chambers `00`–`06`). Permanent Property Locks (`L04`+) lock designated blocks on their first eligible transformation.
- **Environmental Mechanisms:** Flush `Hold` (`Green`-only), `Latch` (player or `Green`), and `Timed` (`Green`-only countdown with physical departure rearming) pressure plates; `AND`/`OR` `UJamMechanismReceiverComponent` gates (`ClosingBlocked` safe doorway checks); cutaway `[W]`/`[S]` wall stairwells (`AWallStairwellActor`); and 2.5D `Green` gravity, edge tipping, chain pushing, and cube stacking.
- **Save, Chamber Select & Recovery:** All 8 chambers (`00`–`07`) are openly accessible in **Select Chamber** from canonical/recorded entry state; players can return via **Play Previous Chamber** in Pause or Failure menus; attempting a swap when out of Resonance Energy triggers the Failure screen (`Retry Chamber`, `Play Previous Chamber`, `Main Menu`); **Settings** includes a persistent **Play Cutscenes: On / Off** toggle.
- **Final Verified Controls:**
  - `A / D`: Move left / right & push/pull grabbed `Green` blocks
  - `Space`: Jump / skip dialog & step cinematics
  - `W / S`: Enter / descend cutaway wall stairwells (carries held `Green` block)
  - `Mouse`: Aim hand-origin Resonance laser (`300 cm` range, requires LOS)
  - `1 / 2 / 3`: Select `Red` / `Blue` / `Green` property (`LMB` confirms group change for `1 pt`)
  - `E`: Shatter targeted `Red` block (`<= 300 cm`) or contact-grab/release adjacent `Green` block (`<= 25 cm`)
  - `Tab`: Toggle Overview Mode (`Mouse Wheel` pan horizontally, `Ctrl + Wheel` or `Up/Down` zoom)
  - `R`: In-place chamber entry snapshot retry
  - `Esc`: Pause menu / dismiss tutorial / skip cinematic

---

## 4. Development & Verification Evidence

- **Pre-Event vs. Jam Window (`git log`):**
  - Pre-theme baseline (`2026-12-11 02:16 – 19:42 IST`, `919c4eb`–`cd52949`): clean UE `5.7.4` C++ starter (`JamStarterGameModeBase`, `Blank_Empty.umap`, Windows DX12/4 GB VRAM scalability, Git LFS, `AndroidFileServer` disabled).
  - Jam-window creation (`2026-12-11 22:25 IST` onward, `dd2ce6a`–release): all puzzle actors, group persistence, camera/overview, 8 chambers, validator, UI, audio, limestone presentation, and cinematics.
- **Verification Results (Post-Cleanup & Optimization):**
  - **Mathematical Campaign Validator (`Scripts/validate_campaign.py`):** `0` errors across all 8 chambers (`L_Level00`–`L_Level07`), verifying both intended direct routes and optimized persistent routes with positive ending Resonance Energy.
  - **Unreal Automation Suite (`UnrealEditor-Cmd.exe ... -NullRHI`):** `48 / 48` passed (`0` failures, `0` skipped) covering `Sprint1A`, `Sprint1B`, `Sprint1B5`, `Sprint1C`, `Sprint1D`, `Sprint2B` (`L00`–`L07`), `UI2B`–`UI5A`, `Presentation`, `Cinematics`, and `Z_Cinematics`.
  - **Compilation (`Build.bat`):** `JamStarterEditor Win64 Development` (`Succeeded`) and `JamStarter Win64 Shipping` (`Succeeded`).
  - **Windows Packaging (`RunUAT BuildCookRun`):** `ExitCode=0 (Success)` in `1m 42s`; manifest confirms all 10 production maps (`L_MainMenu`, `L_Level00`–`L_Level07`, `L_EndingTerrace`) and all 6 `Content/Movies/Tut_*.mp4` tutorial videos cooked.
  - **Packaged Executable Runtime Check:** Launched `SmallBeginnings_Final_Submission\Windows\JamStarter.exe` (`-windowed`), confirmed `"Small Beginnings"` window title, live DX12 Menu rendering (~`1.09 GB` RAM), and clean exit.

---

## 5. External Resources & AI Disclosure Summary

- **Music (CC BY 4.0):** *Moonlight*, *Reverie*, *Solace* (Scott Buckley); *River Flute* (Kevin MacLeod — trimmed seamless ~3:30 loop).
- **3D Models, Materials, Fonts & Audio:** `RobotExpressive` / Quaternius (`CC0 1.0`), Poly Pizza Ruins & `MayanTemple` (`CC0 1.0` & `CC BY 4.0` — Quaternius, Duncan Anderson, Alexandre Thomas/Ashtom, Steve Atkins), `ambientCG` PBR (`CC0 1.0`), `Kenney` Input Prompts & SFX (`CC0 1.0`), `Lucide Icons` (`ISC`), Google Fonts (`Space Grotesk`, `Inter`, `Cormorant Garamond` — `SIL OFL 1.1`). Full table in [`Docs/Licenses.md`](Licenses.md).
- **AI Assistance:** Human-led design, creative direction, puzzle layouts, asset curation, and review by solo developer **Karthik Veeranala**. AI coding tools (**Antigravity** primarily; **OpenCode** review/stonework groundwork; **ChatGPT** puzzle-design structuring; asset-import scripts) assisted with C++ translation, BFS validation, UE Python generation scripts, debugging, testing, and `T_Bg_SanctuaryVista` sky horizon texture generation. Full disclosure in [`Docs/AI_Assistance.md`](AI_Assistance.md).

---

## 6. Clean Submission Screenshots

1. **Atmospheric Main Menu (Packaged `Small Beginnings` Shipping Build):**
   `Docs/Screenshots/01_main_menu.png` (`1280×720`)
2. **Chamber 03 Live Gameplay (HUD, Resonance Groups, Block Emblems, Illuminated Plate & Limestone Sanctuary):**
   `Docs/Screenshots/02_chamber03_gameplay.png` (`1280×720`)

---

## 7. Known Limitations

- Standalone `-RenderOffscreen` software-rate frame spikes during automation can still desynchronize tight frame-count physics assertions on 4 of 48 automated tests, whereas `-NullRHI` executes all `48 / 48` tests deterministically.
- Manual human playthrough across **all** 8 final post-polish chambers inside the newly packaged `SmallBeginnings_Final_Submission` `.exe` beyond automated suite coverage & live menu/chamber smoke checks remains recommended before judging (`L_Level00`–`L_Level07` previously passed `48/48` automation and earlier interactive PIE playtests).
- Internal `.uproject` / binary target identifiers remain `JamStarter` for engine packaging stability while all player-facing branding displays **Small Beginnings**.
