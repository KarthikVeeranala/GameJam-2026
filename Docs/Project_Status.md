# Project Status — Small Beginnings (`v1.0 Release Baseline`)

**Last Updated:** `2026-12-13`  
**Repository:** `https://github.com/KarthikVeeranala/GameJam-2026`  
**Target Engine & Platform:** Unreal Engine `5.7.4` (`Win64` PC, DX12 SM6 + DX11 SM5 fallback)

---

## 1. Consolidated Release Summary

All gameplay mechanics (`Sprint 1A`–`1D`), mathematically validated 8-chamber campaign (`Sprint 2B/2C`, `L_Level00`–`L_Level07`), native UMG menus/HUD/video tutorials, audio/limestone presentation, and opening/chapter/ending cinematics are consolidated onto `main`.

- **Player-Facing Identity:** **Small Beginnings** (`ProjectDisplayedTitle=Small Beginnings`, `ProjectVersion=1.0.0.0` in `Config/DefaultGame.ini`), retaining `JamStarter` internally as the UE module/target identifier to protect serialized asset/package references.
- **Final Release Verification:**
  - **Mathematical Campaign Validation (`Scripts/validate_campaign.py`):** `0` errors across all 8 campaign chambers (`L_Level00`–`L_Level07`), both direct and optimized persistent routes.
  - **Unreal Automation Suite (`UnrealEditor-Cmd.exe ... -NullRHI`):** `48 / 48` tests passed (`0` failed, `0` skipped), covering gameplay (`Sprint 1A`–`1D`), campaign physics (`Sprint 2B`), UMG UI & Audio (`UI2B`–`UI5A`), Presentation, and Cinematics (`C1`, `C2`, `RealMapOpeningAndEndingShowcase`).
  - **Compilation:** `JamStarterEditor Win64 Development` (`Succeeded`) and `JamStarter Win64 Shipping` (`Succeeded`).
  - **Windows Shipping Package:** Successfully built and archived to `C:\GAMEJAM_2026\Builds\SmallBeginnings_Final_Submission\Windows\JamStarter.exe` (`ExitCode=0`, `816` cooked packages, all 10 production maps + all 6 `Tut_*.mp4` videos verified in manifest). Designated fallback preserved intact at `C:\GAMEJAM_2026\Builds\SmallBeginnings_Final_Shipping`.
  - **Runtime Smoke Verification:** Verified `SmallBeginnings_Final_Submission\Windows\JamStarter.exe` launches cleanly with `"Small Beginnings"` window title, live Main Menu UI rendering, zero cook errors, and clean teardown.

---

## 2. Final GPU / Memory Profile (4 GB VRAM Target)

- `Config/DefaultDeviceProfiles.ini`: `sg.ShadowQuality=1`, `sg.GlobalIlluminationQuality=1`, `sg.ReflectionQuality=1`, `sg.FoliageQuality=1`, `sg.TextureQuality=2`, `t.MaxFPS=60`.
- `Config/DefaultEngine.ini`: `r.Streaming.PoolSize=800`, `r.Lumen.TraceMeshSDFs=0`, `AndroidFileServer` disabled (`SecurityToken=` cleared).
- `Source/JamStarter/Private/Presentation/JamChamberArt.cpp`: Batched `UInstancedStaticMeshComponent` limestone/ruins geometry (`SetCastShadow(false)`), clean ashlar backdrops behind chambers, and non-shadow-casting decorative fill/sconce lights so Virtual Shadow Maps trace directional sunlight cleanly.

---

## 3. Historical Archives & Documentation Policy

- Active team/release docs live under `Docs/`:
  - [`README.md`](../README.md) — Public game overview, screenshots, controls, install, team & credits
  - [`Docs/Game_Design.md`](Game_Design.md) — Final rules, mechanics & campaign progression
  - [`Docs/Technical_Architecture.md`](Technical_Architecture.md) — Module/subsystem contracts & architecture
  - [`Docs/Technical_Overview.md`](Technical_Overview.md) — Code-grounded interview & jury reference
  - [`Docs/Level_Design.md`](Level_Design.md) — Chamber specs & validation workflow
  - [`Docs/Decision_History.md`](Decision_History.md) — Design & technical provenance
  - [`Docs/Licenses.md`](Licenses.md) — Reconciled third-party licenses & attributions
  - [`Docs/AI_Assistance.md`](AI_Assistance.md) — Pre-event prep & AI disclosure
  - [`Docs/Submission_Facts.md`](Submission_Facts.md) — Factual jam submission handoff
  - [`Docs/UE5_7_4_Setup_Guide.md`](UE5_7_4_Setup_Guide.md) & [`Docs/Git_Workflow.md`](Git_Workflow.md)
- Intermediate sprint handoffs, superseded PDFs, and build verification logs remain safely preserved in Git history and archived locally outside the repo under `C:\GAMEJAM_2026\Archive\`.
