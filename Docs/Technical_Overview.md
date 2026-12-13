# Small Beginnings — Technical Overview & Jury Reference

> Concise, code-grounded engineering reference complementing [Technical Architecture](Technical_Architecture.md) for jury evaluation and technical interviews. All class names, constants, and flows reflect the verified Unreal Engine `5.7.4` implementation.

---

## 1. System Architecture at a Glance

```mermaid
flowchart LR
    UI["Native UMG Widgets (Source/JamStarter/Public/UI/)"] <--> PC["AJamPuzzlePlayerController & UManipulationComponent"]
    PC --> CHAR["AJamPuzzleCharacter & UJamCharacterMovementComponent"]
    PC <--> RUN["UJamRunSubsystem (GameInstance Persistent State)"]
    RUN <--> RM["ARoomManager (World-Local Snapshot & Wiring)"]
    RM <--> BLK["APropertyBlock (Universal Matter Actor)"]
    BLK <--> PLATE["APuzzlePressurePlate (Hold / Latch / Timed)"]
    PLATE --> RECV["UJamMechanismReceiverComponent (AND / OR / Invert)"]
    RECV --> GATE["AMechanicalGateActor / AWallStairwellActor"]
    RUN <--> PRES["UJamPresentationWorldSubsystem & UJamMusicSubsystem & UJamCinematicSubsystem"]
```

---

## 2. Core Gameplay Systems (Grounded in Source)

### Universal Property Block (`APropertyBlock`)
- **Files:** `Source/JamStarter/Public/World/PropertyBlock.h`, `Source/JamStarter/Private/World/PropertyBlock.cpp`
- **Design Problem:** Instead of authoring separate Blueprints or subclasses per state, every interactive block uses one class (`APropertyBlock`) whose state transitions dynamically between `Neutral` (Grey), `Red` (Breakable), `Blue` (Supportive), and `Green` (Movable).
- **Collider Separation:** Each block composes four specialized colliders synchronized to `BlockDimensions`:
  - `BodyCollider`: Blocks lateral movement across all active properties (and temporarily uses `IgnoreComponentWhenMoving` when colliding with non-Blue overhead/suspended surfaces so characters don't snag under or hover on non-standable ledges).
  - `TopSupportCollider`: Thin (`6 cm`) walkable cap enabled strictly when standable (`Blue`, or grounded/non-falling `Green` so players can jump atop/over `Green` blocks).
  - `LaserTargetCollider`: Query target for cursor-to-`Y=0` line-of-sight traces.
  - `RedTopTrigger`: Overlap trigger that shatters `Red` instances upon player top-contact, distinct from deliberate `E` destruction.
- **Permanent Property Locking:** Instances with `bCanPermanentlyLockProperty` permanently record `LockedProperty` on their first transition into `AllowedLockProperties`. Locked instances stay fixed until Retry, while unlocked group members (or `0`-unlocked-block persistent commits) still update group state and spend `1 pt`.

### Linked Group Propagation & Persistent State (`UJamRunSubsystem`)
- **Files:** `Source/JamStarter/Public/Core/JamRunSubsystem.h`, `Source/JamStarter/Private/Core/JamRunSubsystem.cpp`
- **State Model:** `UJamRunSubsystem` lives on `UGameInstance`, holding the `TMap`/array of authoritative `EPuzzleProperty` values for exactly three immutable groups (`X`, `Triangle`, `Circle`) plus `ManipulationPoints` (initialized from `DefaultStartingPoints`, configured as `10` in `Campaign/campaign_manifest.json`).
- **Call Flow:**
  1. `UManipulationComponent` casts an `ECC_Visibility` trace from the character hand origin onto `Y=0` within `DirectManipulationRange` (`300.0f` cm).
  2. `1`/`2`/`3` sets preview selection (checked against active room `AllowedPropertiesMask`: `L00 = Blue`, `L01 = Blue|Red`, `L02–L07 = All`). Selecting or invalid targeting costs `0`.
  3. `LMB` calls `UJamRunSubsystem::TryChangeGroupProperty`. No-op (same property) or insufficient energy fails cleanly with `0` cost; valid non-noop transitions update the group's authoritative property, debit `1 pt`, broadcast `OnManipulationCommitted`, and notify `ARoomManager` to push the property to all living unlocked blocks of that symbol in the room (unlimited range).
  4. On `ARoomExitActor` completion, completion reward (`1 pt` per chamber `L00–L06`, `0 pt` on `L07`) is granted once via `CompletedRooms`, and the next level's newly loaded blocks query `UJamRunSubsystem` on `ARoomManager::BeginPlay` so group properties persist across rooms.

### Retry Snapshots & Independent Replay (`ARoomManager`, `UJamsaveGame`)
- **Files:** `Source/JamStarter/Public/World/RoomManager.h`, `Source/JamStarter/Private/World/RoomManager.cpp`, `Source/JamStarter/Private/Presentation/JamSaveGame.cpp`
- **Retry (`R`):** At room entry, `ARoomManager` captures `FBlockEntrySnapshot` (authored transform, lock state, alive state) and `UJamRunSubsystem` captures `RoomEntryGroupProperties`, `RoomEntryManipulationPoints`, and `RoomEntryAllowedPropertiesMask`. Pressing `R` restores blocks, plates (`ResetAndRecomputeForSnapshot`), gates, and player spawn **in-place** without reloading the `.umap` level—deterministic and instantaneous.
- **Save, Chamber Select & Backtracking:** `UJamSaveGame` stores campaign progress and user settings (including **Play Cutscenes: On / Off**) via `UJamPresentationSubsystem`. All 8 chambers (`00`–`07`) are open in **Select Chamber** from their recorded or canonical default entry state. When in Chambers `01`–`07`, players can also return via **Play Previous Chamber** (`UJamRunSubsystem::RequestReturnToPreviousRoom`) from the Pause or Failure screens using saved entry snapshots if earlier cross-room choices made a chamber harder. Trying a swap with `0` Resonance Energy triggers `ERoomFailureReason::OutOfManipulationPoints` (`Retry Chamber`, `Play Previous Chamber`, `Main Menu`).

### Green Block Gravity, Pushing, Pulling & Carrying
- **Files:** `Source/JamStarter/Private/World/PropertyBlock.cpp`, `Source/JamStarter/Private/Player/ManipulationComponent.cpp`, `Source/JamStarter/Private/Player/JamCharacterMovementComponent.cpp`
- **Contact-Only Grab (`E`):** Requires physical side-contact within `<= 25 cm` capsule-to-face gap (`MaxGrabDistance`), eliminating remote dragging exploits while snapping flush for push/pull locomotion (`PushPullSpeedScale = 0.35f`, `~210 cm/s` against `MaxWalkSpeed = 600 cm/s`).
- **2.5D Physics & Interactions:** When `Green`, blocks simulate vertical gravity (`GravityAccelerationZ = 980.0f` cm/s², `MaxFallSpeedZ = 1800.0f` cm/s) and tip off ledges once pushed past center. Horizontal movement carries stacked `Green` riders atop the block and chain-pushes adjacent grounded `Green` blocks regardless of symbol (`X`/`Triangle`/`Circle`). Held `Green` blocks ride smoothly up/down inclined stairs (`~26.57°`) and stay attached through cutaway `W`/`S` `AWallStairwellActor` vertical transitions.

### Mechanisms, Plates & Wall Stairwells
- **Plates (`APuzzlePressurePlate`):** Flush (`Z=0` surface) triggers with three modes:
  - **Hold:** Continuous `Green`-block occupancy only.
  - **Latch:** One-way activation by grounded player OR `Green` block until retry.
  - **Timed:** Discrete countdown (`TimedDurationSeconds`, default `5.0f` s, paused during pause/modal tutorials); after expiring or activating, the same block must physically exit the plate region to rearm (`Green -> Blue -> Green` in place cannot refresh the countdown).
- **Receivers & Gates (`UJamMechanismReceiverComponent`, `AMechanicalGateActor`):** Combines linked plate states with `AND` (`AllActive`) / `OR` (`AnyActive`) + optional inversion. Gates track `Closed`, `Opening`, `Open`, `Closing`, and `ClosingBlocked` (blocks doorway obstruction cleanly instead of crushing the player; blocks `ECC_Visibility` laser LOS when shut).
- **Wall Stairwells (`AWallStairwellActor`):** Optional `W`/`S` doorway transitions (`OnWallStairwellHintChanged` + world-projected `[W]/[S]` prompt) temporarily offset the character off the `Y=0` foreground lane inside an enclosed staircase tunnel with manipulation locked, returning deterministically to the paired upper/lower `Y=0` exit landing.

### Camera & Overview Mode (`ARoomCameraActor`)
- **Files:** `Source/JamStarter/Public/World/RoomCameraActor.h`, `Source/JamStarter/Private/World/RoomCameraActor.cpp`
- **Modes:** `FollowPlayer` frames the character closely in 2.5D (`FollowDistanceY = 1250.0f` cm, Y-locked lane clamping). `Tab` toggles `RoomOverview` (`OverviewDistanceY = 3000.0f` cm baseline, zoomed with `Ctrl + Wheel` or `Up/Down`, panned horizontally across room bounds with `Mouse Wheel`) while asserting `EManipulationLockReason::CameraOverview` so aiming/transforms are disabled during inspection.

### Cinematics, Audio & Limestone Presentation
- **Cinematics (`UJamCinematicSubsystem`, `AJamCinematicDirectorActor`):** Plays the Level 00 awakening (`LS_OpeningCinematic` with dormant pose, electronic self-dialogue, and title reveal), per-chamber poetic introductions, and the `L_EndingTerrace` finale (orbiting behind `SK_CapsuleBot` toward `MayanTemple` horizon monument into Summary & Credits), gated cleanly by the Settings **Play Cutscenes** toggle (`bCutscenesEnabled`). Supports `[Esc]`/`[Space]` clean skipping with deterministic `EManipulationLockReason::Cinematic` input cleanup.
- **Presentation (`UJamPresentationWorldSubsystem`, `JamChamberArt.cpp`, `JamStonework.cpp`, `UJamMusicSubsystem`):** Dresses chambers at runtime with triplanar world-projected limestone (`M_Stone_WorldPBR` + ambientCG PBR maps), proscenium border piers (`FrameOuterPier`, `FrameGoldRim`), flanking `NoCollision` background ruins cleanly outside `[Left - 180, Right + 180]`, `SK_CapsuleBot` directional facing/idle emotes, real MP4 tutorial demos (`Content/Movies/Tut_*.mp4`), and continuous crossfaded music (`UJamMusicSubsystem` keeping *River Flute* seamless across Chambers 00–02 and *Reverie* across 03–07).

### Mathematical Validation & Editor Level Construction
- **Validator (`Scripts/validate_campaign.py`):** Models each chamber recipe (`Campaign/L_Level00.json`–`L_Level07.json`) as a discrete state-space graph (player zone reachability, group tuple `(X, T, O)`, destroyed set, semantic `Green` block positions, plate/gate/stairwell states, permanent locks, and carryable energy) and runs weighted minimum-cost search across both single rooms and the linked 8-chamber campaign before UE asset cooking.
- **Level Builder (`Scripts/build_campaign_levels.py`):** Reads the validated JSON recipes into Unreal Editor Python APIs to deterministically spawn structural collision slabs, `APropertyBlock` actors, plates, gates, wall stairwells, lighting, and exit portals cleanly separated from decorative architectural dressing.

---

## 3. Jury & Technical Interview Quick-Answer Guide

1. **What makes *Small Beginnings* distinct from typical color-switch platformers?**  
   Blocks belong to persistent symbol groups (`X`, `Triangle`, `Circle`). Changing **one** accessible block propagates instantaneously across every unlocked block with that symbol in the room *and carries forward* into subsequent chambers (`UJamRunSubsystem`), turning every single click into a spatial and cross-room consequence.
2. **Why choose linked groups + persistent state + limited Resonance Energy?**  
   Those three mechanics embody **"SMALL BEGINNINGS"**: one cheap `1 pt` action near spawn can accidentally break an essential bridge three chambers ahead or lock a critical group permanently. Without limited energy (`10` starting + `+1` completion rewards), players could brute-force every state.
3. **How did you guarantee an 8-room persistent campaign can't become mathematically soft-locked?**  
   Every room recipe (`Campaign/L_Level*.json`) was validated end-to-end by our weighted state-space solver (`Scripts/validate_campaign.py`) across both **direct routes** and **optimized cross-chamber routes** (exploiting inherited group properties so later rooms need fewer swaps) *before* UE level assembly, verifying positive remaining Resonance Energy at the end of Level 07.
4. **Why separate mathematical solvability from Unreal Editor construction?**  
   A BFS graph proves logical reachability and energy conservation, while physical capsule geometry (`42 cm` radius, `90 cm` half-height), jump height (`JumpZVelocity = 500 cm/s`), `300 cm` LOS aiming, `25 cm` grab range, and block stacking tipping still must hold physically in Unreal—so we verified recipes *both* mathematically in Python *and* physically via headless UE automation tests (`47+` test cases).
5. **Why implement gameplay, UI, and stone/ruin dressing in Unreal Engine C++?**  
   Core physics determinism (`Y=0` movement clamping, suspended `IgnoreComponentWhenMoving`, timed plate occupancy edges, in-place entry snapshots, and 4 GB VRAM instanced stonework batching via `UInstancedStaticMeshComponent`) is significantly cleaner, faster, and diff-safe in C++ across a team than tangled Blueprint graphs.
6. **How are cinematics prevented from corrupting gameplay state or leaving controls locked?**  
   `UManipulationComponent` maintains an explicit `EManipulationLockReason` bitmask (`CameraOverview`, `WallStairwell`, `Paused`, `RoomEnded`, `Cinematic`, `Tutorial`). Skipping a cinematic (`UJamCinematicSubsystem::SkipActiveCinematic`) cleanly clears only the `Cinematic` bit, snaps camera ownership back to `ARoomCameraActor`, and never unlocks if another active lock (such as Tutorial Modal) remains set.
7. **Major engineering challenges solved during the 48-hour jam:**  
   - **Floating under suspended blocks & stacked `Green` cube carrying:** Fixed via thin `6 cm` `Blue`-only `TopSupportCollider` + targeted `IgnoreComponentWhenMoving` + chained horizontal delta sweeps with overhead clearance checks.  
   - **RTX 3050 4 GB VRAM headroom & frame pacing:** Controlled via `Config/DefaultDeviceProfiles.ini` (`sg.ShadowQuality=1`, `sg.GlobalIlluminationQuality=1`, `r.Streaming.PoolSize=800`), triplanar instanced stone batching (`UInstancedStaticMeshComponent`), trimmed audio WAV loops, and non-shadow-casting decorative fill/sconce lights.
8. **Post-jam improvements we would prioritize next:**  
   - Extend `L08–L10` optional bonus mastery chambers using the existing recipe/validator pipeline.  
   - Add per-chamber checkpoint volumes mid-room in longer chambers (`L04`+) and optional colorblind pattern overlays directly on block edges for accessibility beyond symbols.
