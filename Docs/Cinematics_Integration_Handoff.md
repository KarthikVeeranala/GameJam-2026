# Cinematics & Narrative Experience — Integration Handoff

**Branch:** `dev1/cinematics-experience` (branched from `7e8ec74`)  
**Worktree:** `C:\GAMEJAM_2026\Projects\JamStarter_Cinematics`  
**Owner:** Narrative, Cinematics & Experience Workstream (parallel to OpenCode `dev1/presentation-p1`)

---

## 1. Architecture Summary

All cinematic flow, camera orchestration, subtitle timing, animation pose overrides, tutorial deferral, and ending map progression are driven through **`UJamCinematicSubsystem`** (`UGameInstanceSubsystem`, `FTickableGameObject`) and transient per-world **`AJamCinematicDirectorActor`** instances.

Crucially, **no production puzzle levels (`L_Level00`–`L_Level07`) were permanently edited.** Opening, Chapter Intro, and Ending framing use relative camera offsets from runtime world anchors (`AJamPuzzleCharacter` start position, `ARoomCameraActor` Follow transform, and `AJamCinematicBotActor` in `L_EndingTerrace`), paired with Sequencer playback of the standalone `ULevelSequence` assets under `/Game/Cinematics/Sequences/`. This eliminates map-merge conflicts with OpenCode's ongoing lighting and environment polish in `dev1/presentation-p1`.

---

## 2. Implemented Sequences & Narrative Flows

### A. Opening Cinematic (`L_Level00`, ~35.4s, New Journey Only)
Triggered automatically on `StartNewJourney(true)` when `UJamPresentationSubsystem::ShouldPlayOpeningCinematicOnRoomEnter()` is true:
1. **`0.0s–5.0s`:** High wide architectural reveal across Chamber 00 limestone diorama; `SK_CapsuleBot` held motionless in settled dormant `Sitting` posture (`0.45` normalized, non-looping, `M_Moonlight` soft tone).
2. **`5.0s–10.0s`:** Smooth crane toward the dormant protagonist.
3. **`10.0s–14.0s`:** Awakening startup chime (`SFX_Confirm_Blue`), `SK_CapsuleBotStanding` transition.
4. **`14.0s–19.0s`:** Curious scan (`SFX_LaserHum`) & `SK_CapsuleBotWave` look-around, settling smoothly into `Idle` at `16.8s`.
5. **`19.0s–25.4s`:** Robot self-dialogue over multi-syllable robotic electronic chirps (`SFX_SelectProperty` / `SFX_InteractPrompt` / `SFX_UI_Click`) & `SK_CapsuleBotYes` nod:
   - `"Systems online. No instructions found."`
   - `"Then... where do I begin?"`
6. **`25.4s–31.6s`:** Subtitles clear; darkened live scrim fades in with `"Nothing begins as something great."` → **`S M A L L  BEGINNINGS`**.
7. **`31.6s–35.4s`:** Smooth transition into **`CHAMBER 00 / THE BEGINNING / "Everything begins somewhere."`** while aligning to `ARoomCameraActor` and bridging music to `M_RiverFlute` (`Chambers00_02`).
8. **Handoff / Skip (`[Esc]`, `[Space]`, or Skip button):** Restores `Gameplay` locomotion pose, clears `EManipulationLockReason::Cinematic`, restores HUD visibility, consumes `bPendingOpeningCinematic`, and activates deferred `Tut_BlueSupport`. Does **not** replay on `RequestRetryCurrentRoom()` or `ContinueSavedJourney()`.

### B. Chapter Introductions (Chambers 00–07, `3.8s–4.4s`)
- Parameterized via `FJamChapterCinematicConfig` (`UJamCinematicSubsystem::GetAllChapterCinematicConfigs()`), sweeping smoothly onto `ARoomCameraActor` while `WBP_CinematicOverlay` displays canonical Chamber Index, Title, and Quote (`JamPresentationSubsystem::ChapterCatalog`).
- Plays on campaign room progression (`HandleRunRoomCompleted` sets `bPendingChapterIntro = true` when advancing to a next chamber) and `LaunchChamberReplay(Index)`.
- Never replays on `RequestRetryCurrentRoom()` or `ContinueSavedJourney()`.

### C. Ending Cinematic (`/Game/Maps/L_EndingTerrace`, ~33.5s) & Finale
- On finishing Chamber 07 in campaign mode (non-replay, when `L_EndingTerrace` exists and `bAutoLaunchEndingOnCampaignComplete == true`), `UJamPresentationSubsystem` persists completion & duration once immediately, then `UJamCinematicSubsystem` opens `/Game/Maps/L_EndingTerrace` (`AJamEndingGameMode` + `AJamEndingPlayerController`).
- **`0.0s–7.5s`:** `AJamCinematicBotActor` walks out from the threshold limestone archway (`SK_CapsuleBotWalking` + robotic footsteps combining pitch-shifted stone taps and subtle servo ticks, matching global `AJamPuzzleCharacter` footsteps) onto the sunlit horizon promenade.
- **`7.5s–19.0s`:** Smooth camera orbit behind the robot (`CachedBotEndLocation + (-360, 125, 125)`, `FOV = 56°`) frames the small protagonist in the foreground looking out across the canyon toward a colossal stepped limestone temple monument (`/Game/Art/Environment/EndingMonument/MayanTemple`) rising ahead (`M_Solace`).
- **`19.0s–33.5s`:** `ShowEndingTitle` reveals `"It was never about how far you had come."` → `"It was about what had begun."` → **`S M A L L  BEGINNINGS`** → **`"And still, we begin."`**.
- **Completion or Skip (`[Esc]`, `[Space]`, or Skip button):** Cleanly opens **`WBP_CampaignCompleteScreen`** populated via `GetCampaignSummaryData()`, with working **`Play Again`**, **`Credits`** (`WBP_Credits`), and **`Return to Main Menu`**. Because `L_EndingTerrace` uses `AJamEndingGameMode` rather than `ARoomManager`, saved Chamber 07 stats are never overwritten.

### D. Subtle Main Menu Camera Motion (`JamMainMenuMode`)
- `AJamMainMenuPlayerController::PlayerTick` applies slow gentle breathing motion (`±14 cm` X, `±5 cm` Z) to the existing menu camera and automatically respects `UJamSettingsSaveGame::bReducedCameraEffects`.

---

## 3. Files Added & Shared Hook Touchpoints

### New Files (`dev1/cinematics-experience`)
- `Source/JamStarter/Public/Cinematics/JamCinematicSubsystem.h` & `Private/Cinematics/JamCinematicSubsystem.cpp`
- `Source/JamStarter/Public/Cinematics/JamCinematicDirectorActor.h` & `Private/Cinematics/JamCinematicDirectorActor.cpp`
- `Source/JamStarter/Public/Cinematics/JamEndingGameMode.h` & `Private/Cinematics/JamEndingGameMode.cpp`
- `Source/JamStarter/Private/Tests/JamCinematicTests.cpp`
- `Scripts/Cinematics/build_cinematics_and_ending.py`
- `Content/Cinematics/Sequences/LS_OpeningCinematic.uasset`
- `Content/Cinematics/Sequences/LS_ChapterIntroTemplate.uasset`
- `Content/Cinematics/Sequences/LS_EndingCinematic.uasset`
- `Content/Maps/L_EndingTerrace.umap`

### Modified Shared Files (Minimal Merge Surface)
| File | Change & Purpose |
| :--- | :--- |
| `Source/JamStarter/JamStarter.Build.cs` | Added `"LevelSequence"`, `"MovieScene"`, `"MovieSceneTracks"`, `"CinematicCamera"`. |
| `Source/JamStarter/Public/Core/JamPuzzleTypes.h` | Widened `EManipulationLockReason` to `uint16` and added `Cinematic = 1 << 8`. |
| `Source/JamStarter/Public/Player/ManipulationComponent.h` & `.cpp` | Widened `ManipulationLockMask` to `uint16`; added `"Cinematic Playing"` feedback message. |
| `Source/JamStarter/Public/Presentation/JamPresentationTypes.h` | Added `EJamCinematicOverlayMode::LiveSequence`, `EJamCinematicKind`, `EJamCinematicBotPose`, `FJamChapterCinematicConfig`. |
| `Source/JamStarter/Public/Presentation/JamCapsuleBotAnimInstance.h` & `.cpp` | Added `SetCinematicPoseOverride` (with `InStartNormalized` and `0.0f` freeze rate) / `ClearCinematicPoseOverride` + auto-loading of `Sitting`, `Standing`, `Wave`, `Yes`, `No` sequences. |
| `Source/JamStarter/Public/Player/JamPuzzleCharacter.h` & `.cpp` | Layered robotic servo click (`SFX_UI_Click` pitched `1.56`/`1.72`) with pitch-shifted stone tap (`1.18`) for global footsteps. |
| `Source/JamStarter/Private/Presentation/JamPresentationSubsystem.cpp` | Armed `bPendingChapterIntro = true` when `HandleRunRoomCompleted` advances to a valid next campaign room. |
| `Source/JamStarter/Public/Core/JamRunSubsystem.h` & `.cpp` | Added `SetDeferEntryTutorial` / `ActivateDeferredEntryTutorial` so `Tut_BlueSupport` and entry modals wait until Opening/Chapter intro ends. |
| `Source/JamStarter/Public/Player/JamPuzzlePlayerController.h` & `.cpp` | Blocked movement/overview/pause during cinematics; routed `Esc`/`Space` to `SkipActiveCinematic()`; guarded `BindRoomCamera()`. |
| `Source/JamStarter/Private/World/PuzzlePressurePlate.cpp` | Frozen `Timed` plate countdown timer while `IsCinematicActiveForWorld` is true. |
| `Source/JamStarter/Public/UI/JamCinematicOverlayWidget.h` & `.cpp` | Added runtime subtitle card, top/bottom letterbox bars, scrim override control, `LiveSequence` mode, and `AdvanceOverlayPresentation`. |
| `Source/JamStarter/Public/UI/JamGameHUDWidget.h` & `.cpp` | Subscribed to `OnCinematicStateChanged`; collapsed `RootCanvas` while a cinematic is active. |
| `Source/JamStarter/Public/UI/JamCampaignCompleteScreenWidget.h` & `.cpp` | Added `OnCreditsRequested` delegate wired from `Btn_Credits`. |
| `Source/JamStarter/Public/UI/JamMainMenuMode.h` & `.cpp` | Added `ReducedCameraEffects`-aware gentle camera breathing on `L_MainMenu`. |
| `Source/JamStarter/Private/Tests/JamPresentationTests.cpp` | Disabled auto ending travel + skipped active intros during `StageF_ProductionCampaignShowcase` to keep existing UI capture tests intact. |
| `Config/DefaultGame.ini` | Added `/Game/Maps/L_EndingTerrace` to `+MapsToCook` and `/Game/Cinematics` to `+DirectoriesToAlwaysCook`. |

---

## 4. Recalibration Notes After Merging OpenCode's Environment Work

1. **Camera Offsets:** If OpenCode moves `PlayerStart`, walls, or `ARoomCameraActor` distances in any chamber (`L_Level00`–`L_Level07`), tweak the relative offset vector for that chamber inside `UJamCinematicSubsystem::BuildDefaultChapterConfigs()` or Opening camera beat points (`UpdateOpeningTimeline`). All Opening coordinates stay strictly in the open `+Y` corridor (`Y >= +430 cm`) to avoid back-wall/column intersections.
2. **Soundtrack & Audio Preserved:** None of the 4 soundtrack tracks (`M_Moonlight`, `M_RiverFlute`, `M_Reverie`, `M_Solace`) or `UJamAudioSubsystem` pooling rules were altered.
3. **Shipping Packaging Reminder:** Ensure `DefaultGame.ini` retains `+MapsToCook=(FilePath="/Game/Maps/L_EndingTerrace")` and `+DirectoriesToAlwaysCook=(Path="/Game/Cinematics")` when merging `dev1/presentation-p1` and `dev1/cinematics-experience` into `main`.
