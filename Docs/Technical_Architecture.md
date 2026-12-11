# Small Beginnings — Living Technical Architecture

Status: proposed engineering contracts, not implemented. 2026-12-11. Source: [architecture v0.1 PDF](Game_Architecture.pdf) and [GDD v0.8](Small_Beginnings_GDD_v0.8.pdf). See [game rules](Game_Design.md), [level workflow](Level_Design.md), [status](Project_Status.md), [collaboration](AI_Collaboration_Protocol.md). Actual starter has a single runtime module and minimal AJamStarterGameModeBase; reconcile names before coding. UE 5.7.4 only, preserve current config, Windows and 4 GB VRAM/16 GB RAM budget.

## Proposed ownership and contracts
| Component | Responsibility |
|---|---|
| EPuzzleProperty / EPuzzleGroup | Blueprint-visible enums N/R/B/G and X/T/O; N not selectable |
| APropertyBlock | Stable room-local instance ID, immutable group, dimensions, mesh/collision/material; ApplyProperty, CanGrab, DestroyInstance |
| UJamRunSubsystem (GameInstanceSubsystem) | Authoritative group tuple, balance, room index, entry history; TryChangeGroup/GetGroupProperty, OnGroupChanged/OnBalanceChanged; no world actor pointers |
| ARoomManager | World-local living registry, inherited state application, snapshots, timers, exit/failure |
| AJamPuzzleCharacter / controller | Plane movement, input, camera view target |
| UManipulationComponent | ResolveTarget, Preview, Confirm, Interact, Begin/EndGrab |
| GameMode/exit | Coordinate lifecycle with room manager; no competing state owner |
| UMG | Read-only HUD via events, requests property selection/retry, no direct balance writes |

C++ owns invariants/transactions/state; Blueprint children configure presentation and approved geometry. Publish exact class/asset paths, exposed fields, plane, collision profiles, dimensions and measured jump reach before Dev 2 consumes interfaces. Names above provisional; no interfaces yet verified.

## Runtime flow
Validate living direct target, active property, range/LOS, balance; reject invalid and same-property requests without debit. Commit synchronously on game thread: debit once, change exactly one group, notify living members, update collision/material, release invalid grab and refresh HUD. Registry or weak refs/delegates, no global actor scan each frame. Cursor trace selects candidate; player-origin trace validates. Revalidate on confirm; beam cosmetic.
X/Z gameplay plane, fixed Y; proposed CharacterMovement plane normal (0,1,0). Camera fixed side-on. Non-blue collision is highest technical risk: prototype lateral volumes + blue-only top support + red top-contact trigger; if floor checks find unintended support, test explicit floor filtering. On support loss invalidate movement base/recheck floor. Red destruction idempotent. Test capsule edges and trapping; permanent geometry separate. Proposed 100 uu grid, 500 uu range, ~84 cm capsule diameter/180 cm height; measure jump range/height before layout lock.
Green cursor projected onto plane, swept motion toward clamped target, one held actor, fixed Y, reach/LOS reevaluated, no overlap with player or tunneling. Release safely on state change, failure or travel. Avoid unconstrained physics for MVP.

## Lifecycle
Capture entry tuple/balance; apply group state to authored room instances. Snapshot stable ID, existence, transform, group tuple, balance, player transform and authored gate/carrier/timer state. Restore by ID; recreate from authored record or hidden/disabled actors; full retry may reload map. Rebuild registry and refresh UI; clear grab/preview. Guard exit overlap: award once and travel; rollback truncates future history. See game design for recovery policy.

## Offline mathematical validation
For human-approved room layout, model state as (X,T,O, player region, destroyed IDs, discrete block positions, gate/timer phase, balance; held object if relevant). Four possibilities per group = 64 tuples, 27 fully assigned; filter only reachable entry states and model neutral as non-selectable. Edges model legal movement, group change, destruction, grab/release and wait; require reach/LOS/support/placement and sufficient resources. With unit manipulation cost and zero physical cost use 0–1 BFS or Dijkstra for nonnegative configurable costs. Include alternate exit tuples, resource balance and reward-relevant path metrics; do not prune alternatives unless dominance is justified. Record witness actions, min cost by entry/exit, unsolvable states and recovery paths; distinguish unknown abstractions from proof. Cross-room dynamic programming propagates reachable tuple/balance pairs and predecessor routes, applying reward once after exit; check affordability at each step, not just total. No finalized budget until whole campaign route and PIE agree. Model is offline (Python proposed), not runtime dependency. Continuous geometry, timing and jumps require actual PIE replay; model alone cannot certify them.

## Editor-time construction (approved approach; mechanics/tooling proposed)
Human-authored reviewed room data → offline structural/route validation → deterministic editor-time construction → inspection and PIE → approved saved map. Not procedural/random puzzle generation, runtime spawning pipeline, nor an AI choosing puzzle solutions. Human owns all topology, intended routes, progression and edits. Proposed input contract (schema/version and format subject to approval): room ID/revision, map destination, coordinate units/plane, spawn/exit, permanent geometry transforms/dimensions, stable block IDs/group/initial transform/dimensions, checkpoints and optional authored gates/carriers, target asset/class references. Route evidence stays with level recipe. No per-block initial color override. Validate IDs, bounds, references, overlaps, required entities and selected map ownership before editing.
Candidate tools: UE Editor Python or Editor Utility tooling, exact APIs/plugins/modules to be inspected and approved in separate sprint; no changes in this documentation task. Construct only in explicitly assigned map; dry-run/preview intended operations; abort on missing assets or mismatched schema; use stable generation IDs and reconcile only generated actors (preserve manual dressing, never overwrite unowned content). Re-running identical input should produce equivalent actor set/transforms, without duplicates. Save only after inspection; no unattended Git integration. Keep editor-only dependencies out of packaged game. Dev 1 owns core/interface and tooling approval; Dev 2 owns assigned main maps and inspection/assembly; separate test gym and branches, coordinate binary ownership and save/close before commit; LFS applies. Fallback: human places the same approved recipe manually if tooling threatens schedule.

## Gates (Sprint 1A PIE confirmed; Sprint 1B automated verified, interactive PIE pending)
A: compile, plane movement, camera, group independence, persistence, generated Sprint 1A assets & cross-map travel verified in automation and confirmed in interactive PIE (`dev1/sprint1a-core-foundation` commit `dd2ce6a`). B: preview/cancel/no-op, direct LOS/range (`300 cm`), individual red destruction, non-blue support loss, platform-bound `E`+`A/D` Green push/pull, and 2.5D follow/`Tab` Overview camera automated verified (`8/8` `Sprint1A` + `6/6` `Sprint1B` = `14/14` passing); interactive human PIE playtest pending on `dev1/sprint1b-manipulation`. C: one room end-to-end, retry, exact debit, map transition, package smoke. D: rooms 1–3 then 4–7, checkpoints/timing, route evidence and editor construction equivalence. E: feature lock, complete packaged playthrough, clean exit and performance.
Regression: every property transition; same-color independent groups; destroyed stays absent; moved transform persists; no stale references; zero points reachable; snapshots/rollback and idempotent exit; invalid/no-op actions free. Editor generation: dry-run invalid recipe, correct actor IDs/groups/placement, regenerate without duplicates or manual actor loss, review changed map paths, actual PIE witness replay. See status for evidence; no new plugin or code/config change without pre-implementation gate.

---

## Sprint 1A Implemented Architecture & Blueprint Integration Contract (Developer 2)

Status as of `2026-12-11` (`dev1/sprint1a-core-foundation`): Sprint 1A C++ foundation, Sprint 1A test assets, and two Developer 1 test maps are implemented and verified in Unreal automation and asset checks; interactive PIE tuning remains pending human playtest. `IPuzzleInteractable`, `UManipulationComponent`, laser targeting, Green grab/reposition, HUD widgets, checkpoints/snapshots, offline solver, and production Level Builder remain deferred to subsequent sprints.

### Implemented C++ Classes & Core Assets

| Layer | C++ Class / Asset | Location | Notes / Invariants |
|---|---|---|---|
| Enums | `EPuzzleProperty`, `EPuzzleGroup` | `Source/JamStarter/Public/Core/JamPuzzleTypes.h` | `Neutral` (not selectable), `Red`, `Blue`, `Green`; `X`, `Triangle`, `Circle` (`T` / `O` / `X` display symbols). |
| Persistent State | `UJamRunSubsystem` (`UGameInstanceSubsystem`) | `Source/JamStarter/Public/Core/JamRunSubsystem.h` | Sole owner of group tuple & `ManipulationPoints`; holds no world actor pointers. Exposes `GetGroupProperty`, `GetManipulationPoints`, `GetCurrentRoomIndex`, `GetChangeCost`, `OnGroupPropertyChanged`, `OnManipulationPointsChanged`. |
| Room Registry | `ARoomManager` | `Source/JamStarter/Public/World/RoomManager.h` | Place exactly 1 per room; performs initial scan + idempotent `RegisterBlock`; binds `OnGroupPropertyChanged`; `GetLivingBlocksForGroup`, `GetRegisteredBlockCount`. |
| Puzzle Block | `APropertyBlock` / `BP_PropertyBlock` | `Content/Core/Blueprints/BP_PropertyBlock` | Universal block. Configures `Group`, `BlockId`, `BlockDimensions`. Read-only `GetCurrentProperty()`, `IsAlive()`, `CanGrab()`; events `OnBlockPropertyApplied`, `OnBlockDestroyed`; `DestroyInstance()`. |
| Camera | `ARoomCameraActor` | `Source/JamStarter/Public/World/RoomCameraActor.h` | 2.5D side-on camera (`+Y` facing `-Y`, `Yaw = -90`): close `FollowPlayer` (`FollowDistanceY = 1250 cm`) clamped to room bounds + `Tab` `RoomOverview` pull-back & mouse-wheel pan. |
| Movement | `UJamCharacterMovementComponent` | `Source/JamStarter/Public/Player/JamCharacterMovementComponent.h` | Enforces `Y = 0` plane (`FixedPlaneY = 0.0f`); provisional `JumpZVelocity = 500.0f`, `AirControl = 0.05` (default), `FloorRestingEdgeSlideSpeed = 350.0f`. |
| Character | `AJamPuzzleCharacter` / `BP_JamPuzzleCharacter` | `Content/Core/Blueprints/BP_JamPuzzleCharacter` | `42 cm` radius / `90 cm` half-height (`84 cm` width, `180 cm` height). Configured with `MoveAction = IA_Move`, `JumpAction = IA_Jump`. |
| Controller | `AJamPuzzlePlayerController` / `BP_JamPuzzlePlayerController` | `Content/Core/Blueprints/BP_JamPuzzlePlayerController` | Assigns `DefaultMappingContext = IMC_JamPuzzle`, binds player-follow camera + `Tab` Overview mode (`ToggleCameraOverview`, `PanOverviewCamera`), non-shipping `M` map switch + debug HUD. |
| GameMode | `AJamPuzzleGameMode` / `BP_JamPuzzleGameMode` | `Content/Core/Blueprints/BP_JamPuzzleGameMode` | Subclasses `AJamStarterGameModeBase`; defaults to `BP_JamPuzzleCharacter` and `BP_JamPuzzlePlayerController`. |
| Input & Materials | `IA_Move`, `IA_Jump`, `IMC_JamPuzzle`, `M_PuzzleBlock_Base`, `M_PermanentGeo` | `Content/Core/Input/`, `Content/Core/Materials/` | `IMC_JamPuzzle`: `A` (Negate) / `D` -> `IA_Move` (`Axis1D`), `SpaceBar` -> `IA_Jump` (`Boolean`). `M_PuzzleBlock_Base` exposes `Color` vector parameter. |
| Test Maps (Dev 1) | `L_GameplayTest`, `L_PersistenceTest` | `Content/Maps/` | `Blank_Empty.umap` preserved untouched. `Scripts/setup_sprint1a_assets.py` (editor-only `PythonScriptPlugin` `"TargetAllowList": ["Editor"]`) is idempotent and aborts cleanly if targets exist. |

### Authoring Rules for Level Assembly (Developer 2)
1. **World Settings & Actors:** Set `WorldSettings -> Default GameMode` (or `GameMode Override`) to `BP_JamPuzzleGameMode`. Place `PlayerStart` at `Y = 0`, one `ARoomManager`, and one `ARoomCameraActor` on `+Y` facing `-Y` (`bEnforceSideOnOrientation = true`).
2. **Coordinate Plane:** Gameplay runs strictly in the **X/Z plane at `Y = 0`** (`+X` screen-right, `+Z` screen-up).
3. **Placing Puzzle Blocks:** Drag `BP_PropertyBlock` into the room at `Y = 0`. Set `Group` (`X`, `Triangle`, `Circle`), unique non-empty `BlockId`, and `BlockDimensions` (`X` width, `Y` depth, `Z` height, minimum `20 cm`). Never author per-room starting colors — blocks always inherit `UJamRunSubsystem` group state on room entry (`Neutral` on initial start). `CurrentProperty` is read-only to Blueprints.
4. **Collision Model (Verified in Automation):**
   - `LaserTargetCollider`: Query-only outer box (ignores `Pawn`) for Sprint 1B cursor/laser traces.
   - `TopSupportCollider`: Disjoint `6 cm` top cap active **only when `Blue`**, providing stable walking/jumping support without seams across flush blocks.
   - `BodyCollider`: Lateral blocking collider (`NonBlueBody` tag, unwalkable slope override). When descending onto a **suspended** `Neutral`/`Green` block, `UJamCharacterMovementComponent` temporarily registers per-component `IgnoreComponentWhenMoving` so the character falls cleanly (`MOVE_Falling`), clearing on exit, destruction, or switch to `Blue`.
   - **Floor-Resting Non-Blue Compromise (Option 2 Prototype):** When permanent geometry blocks safe fall-through beneath a floor-resting `Neutral`/`Green` block, `UJamCharacterMovementComponent` initiates a deterministic collision-aware edge slide (`FloorRestingEdgeSlideSpeed = 350.0f` cm/s) toward the nearest outer `X` edge (`-X` tie-breaker on exact center), falls back to the opposite edge if blocked, aborts cleanly if both edges are blocked (never teleports, launches, or clips through walls/blocks), and cancels immediately if the block switches to `Blue` or is destroyed.
   - `RedTopTrigger`: Overlap sensor on top face active only when `Red`; triggers idempotent single-instance `DestroyInstance()` without affecting sibling instances in the same group.
5. **Measured Provisional Movement Metrics (`JumpZVelocity = 500`, `AirControl = 0.05`):**
   - Character capsule: `84 cm` diameter (`42 cm` radius), `180 cm` total height.
   - Measured in `JamStarter.Sprint1A.A1_MovementPlaneCameraAndJump`: Max jump height `127.5 cm` (lands cleanly onto `100 cm` platforms; blocked by `200 cm` walls from ground), stationary horizontal jump reach `48.2 cm`, running horizontal jump reach `566.7 cm`, `FinalY = 0.000`.

---

## Sprint 1B Implemented Manipulation System & UMG Contract (Developer 2)

Status as of `2026-12-11` (`dev1/sprint1b-manipulation` -> merged to `main`): `UManipulationComponent`, close 2.5D follow camera + `Tab` Overview panning with frozen controls, `300 cm` range, `E` platform-bound `A/D` Green push/pull (`PushPullSpeedScale = 0.35` / `~210 cm/s`), Red deliberate break, and UMG getters/events are implemented and automated verified (`8/8` `Sprint1A` + `6/6` `Sprint1B` including flush-stance left-pull regression, plus `Win64 Shipping` compile). Core Sprint 1B PIE mechanics passed human verification except final left-pull relative-overlap fix and slower push/pull speed tuning awaiting quick human PIE re-check. Checkpoints, exit triggers, retry snapshots, offline solver, and production Level Builder remain deferred to Sprint 1C+.

### Actual Input Bindings (`Content/Core/Input/IMC_JamPuzzle`)
- `A` / `D` (`IA_Move`, `Axis1D`): Planar movement (`-X` / `+X`), or synchronized horizontal Push/Pull (`PushPullSpeedScale = 0.35`, `~210 cm/s` at `MaxWalkSpeed = 600`) when attached to a Green block via `E`. Frozen during `Tab` Map Overview.
- `SpaceBar` (`IA_Jump`, `Boolean`): Jump (disabled while holding a Green block or in `Tab` Map Overview).
- Mouse Cursor: Continuous ray deprojection intersected with `Y = 0` (`UManipulationComponent::IntersectRayWithPlaneY`, rejects parallel/behind rays).
- `1` / `2` / `3` (`IA_SelectRed`, `IA_SelectBlue`, `IA_SelectGreen`): Selects active manipulation property (`Red`, `Blue`, `Green`; `Neutral` non-selectable). Does not mutate world state. Locked during Overview.
- `LeftMouseButton` (`IA_ConfirmManipulation`, `ETriggerEvent::Started`): Revalidates direct target and calls `UJamRunSubsystem::TryChangeGroupProperty`. Debits `1` point once per group change; cancel/no-op/invalid costs `0`. Locked during Overview.
- `E` (`IA_Interact`, `ETriggerEvent::Started`): Detaches held Green block regardless of cursor location; otherwise on a valid direct target, attaches a platform-supported `Green` block (`TryGrabBlock`) or destroys an individual `Red` block (`DestroyInstance()`, `0` cost). Locked during Overview.
- `Tab` (`IA_ToggleCameraOverview`, `ETriggerEvent::Started`): Toggles `ARoomCameraActor` between close 2.5D `FollowPlayer` and pulled-back `RoomOverview` (auto-releases held block, clears laser/previews, freezes gameplay controls until toggled back).
- `MouseWheelAxis` (`IA_PanOverviewCamera`, `Axis1D`): Pans Overview camera horizontally inside `[OverviewMinX, OverviewMaxX]`.
- `M` (non-shipping `AJamPuzzlePlayerController` binding only): Temporary bidirectional transition between `L_GameplayTest` and `L_PersistenceTest`.

### Targeting, Camera, Preview & Green Platform Push/Pull Rules
- **Provisional Constants:** Starting `ManipulationPoints = 10`, `PrototypeChangeCost = 1`, `DirectManipulationRange = 300.0 cm`, `MaxGrabRadius = 300.0 cm`, `FollowDistanceY = 1250.0 cm`, `FollowOffsetZ = 80.0 cm`, `OverviewDistanceY = 3000–3200 cm`, `OverviewPanStep = 260.0 cm`, unlimited group propagation range.
- **Direct Validation:** Camera-origin `ECC_Visibility` trace picks visible `APropertyBlock` (no cursor proximity snapping past occluders), then player-origin `ECC_Visibility` trace (`GetManipulationOrigin()` at `Y = 0`) verifies unobstructed LOS and distance `<= 300.0 cm` to the beam contact point.
- **2.5D Follow & Overview Camera (`ARoomCameraActor`):** Smoothly follows player `X`/`Z` clamped inside room bounds (`RoomMinX/MaxX`, `RoomMinZ/MaxZ`) at `FollowDistanceY = 1250 cm`. `Tab` pulls back to `OverviewDistanceY`, unlocks Mouse Wheel panning (`OverviewMinX..OverviewMaxX`), and invokes `UManipulationComponent::SetManipulationLocked(true)`.
- **Previews:** Shared `UJamRunSubsystem::CanChangeGroupProperty` validates target eligibility; `ARoomManager::GetLivingBlocksForGroup` toggles `APropertyBlock::SetPreviewHighlight` across every living sibling (`M_PuzzleBlock_Base` `HighlightColor` * `HighlightStrength` -> `EmissiveColor`) without altering `CurrentProperty`, collision, or points. Automatically clears/refreshes on target loss, LOS/range change, destruction, group change, balance change, Overview toggle, or map travel.
- **Green Platform-Constrained Push/Pull (`MovePlayerAndHeldBlockByDeltaX`):**
  - Attaching (`E`) requires grounded player, no player capsule overlap, and valid platform support underneath both bottom edges of the block (`IsBlockSupportedOnPlatform`: permanent geometry or living `Blue` `TopSupportCollider`, ignoring `NonBlueBodyTag`).
  - Moving (`A`/`D`) keeps `Z` locked (`HeldLockedZ`) and sweeps BOTH player capsule (`ECC_Pawn`) and block (`ECC_WorldDynamic`, `<= 15 cm` sub-steps, `0.25 cm` tangential skin) ignoring each other, taking the minimum unobstructed fraction, clamping both bottom corners at platform edges/pit drop-offs and keeping the player grounded.
  - Preserves moved X position across property changes (`Green -> Blue`), and auto-releases cleanly on non-Green transition, destruction, support/LOS/range loss, Overview toggle, or map transition.

### UMG Integration Contract (Read-Only Widgets)
Initialize widgets on Construct from current getters, then subscribe to delegates (no per-frame polling or independent authoritative copies):
- **Access:**
  - Subsystem: `Get Game Instance` -> `Get Subsystem (JamRunSubsystem)` (`UJamRunSubsystem`)
  - Component: `Get Owning Player Pawn` -> `Cast to BP_JamPuzzleCharacter` -> `Get Manipulation Component` (`UManipulationComponent`)
- **Read-Only Getters:**
  - `UJamRunSubsystem`: `GetManipulationPoints()`, `GetGroupProperty(EPuzzleGroup)`, `GetCurrentRoomIndex()`, `GetChangeCost()`, `CanChangeGroupProperty(...)`
  - `AJamPuzzleCharacter`: `TryEnterWallStairwell(bool bAscending)`, `IsTraversingWallStairwell()`, `GetWallStairwellHintText()`, `GetManipulationComponent()`, `GetJamMovementComponent()`
  - `AJamPuzzlePlayerController`: `IsCameraOverviewActive()`, `GetRoomCameraActor()` (`OnCameraOverviewChanged(bool bInOverviewMode)`)
  - `UManipulationComponent`: `GetSelectedProperty()`, `GetTargetBlock()`, `HasValidDirectTarget()`, `GetTargetRejectionReason()`, `GetCurrentPreviewState()` (`FManipulationPreviewState`), `GetHeldBlock()`, `IsHoldingBlock()`, `CanInteractWithTarget()`, `GetLastFeedbackMessage()`, `IsManipulationLocked()`, `GetTargetDistance()`, `GetDirectManipulationRange()`
- **Event Delegates (`BlueprintAssignable`):**
  - `UJamRunSubsystem::OnManipulationPointsChanged(int32 OldBalance, int32 NewBalance)`
  - `UJamRunSubsystem::OnGroupPropertyChanged(EPuzzleGroup Group, EPuzzleProperty OldProperty, EPuzzleProperty NewProperty)`
  - `UManipulationComponent::OnSelectedPropertyChanged(EPuzzleProperty NewProperty)`
  - `UManipulationComponent::OnTargetChanged(APropertyBlock* NewTarget, bool bInRangeAndLOS)`
  - `UManipulationComponent::OnPreviewChanged(const FManipulationPreviewState& PreviewState)`
  - `UManipulationComponent::OnHeldBlockChanged(APropertyBlock* NewHeldBlock)`
  - `UManipulationComponent::OnManipulationFeedback(bool bSucceeded, EManipulationRejectionReason RejectionReason, FString FeedbackMessage)`
  - `UManipulationComponent::OnLaserBeamUpdated(FVector StartPoint, FVector EndPoint, bool bHasTarget, bool bTargetValid, EPuzzleProperty ActiveProperty)`
- **HUD Enums:** `EPuzzleProperty` (`Neutral`, `Red`, `Blue`, `Green`), `EPuzzleGroup` (`X`, `Triangle`, `Circle`), `EManipulationRejectionReason` (`None`, `NoTarget`, `OutOfRange`, `BlockedLOS`, `SameProperty`, `NonSelectableProperty`, `InsufficientPoints`, `InvalidForAction`, `AlreadyHolding`).

### Known Limitations & Risks
- Cosmetic laser (`LaserBeamMesh`) uses a simple dynamic-colored `Cube` strip (`CosmeticBeamYOffset = 15 cm`); final VFX shader/ribbon polish is deferred.
- Floor-resting Green block grab preserves Sprint 1A's Option 2 edge-slide compromise for vertical drops; rotated non-axis-aligned puzzle blocks should continue to be tested explicitly if authored later.

---

## Sprint 1B.5 Architectural Level Design Foundation

Status as of `2026-12-12`: Constructed, automated-verified, and **human PIE confirmed** (`dev1/sprint1b5-architectural-foundation` merged to `main`) for `Content/Maps/L_ArchitecturePrototype.umap`, the reusable editor-only Python architectural kit (`Scripts/setup_sprint1b5_architecture.py`), and `AWallStairwellActor` (`W`/`S` interior wall-stairwell traversal).

### Reusable Architectural Modules (`Scripts/setup_sprint1b5_architecture.py`)
All modules use grid-aligned `StaticMeshActor` primitives (`/Engine/BasicShapes/Cube`) and neutral placeholder `MaterialInstanceConstant`s under `Content/Core/Materials/Architecture/` (`MI_Arch_GameplayFloor`, `MI_Arch_GameplayTrim`, `MI_Arch_StairTread`, `MI_Arch_BackgroundWall`, `MI_Arch_BackgroundRecess`, derived from `M_PermanentGeo`; Developer 2's `Content/Art/**` and `Content/UI/**` remain untouched):
- `build_floor_slab` / `build_wall` (`Y = -90..+90`, `BlockAll`): Seam-free `[min_x, max_x] × [min_z, max_z]` permanent floors, raised terraces (`Z = -200, 0, +120, +260, +345`), boundary walls, elevated recess shelves (`150 cm` deep), and overhead LOS baffles.
- `build_staircase_with_ramp` (`20 cm` visual rise × `40 cm` visual run `NoCollision` treads + `26.57°` continuous `BlockAll`, `hidden_in_game = True` ramp collider): Slope angle is well within UE 5.7.4 `WalkableFloorZ = 0.71` (`~44.77°`), preventing `MaxStepHeight = 45 cm` vertical step-bobbing in close `FollowPlayer` camera view while keeping visual treads inert to capsule collision, laser `ECC_Visibility`, and Green `IsBlockSupportedOnPlatform` sweeps (Green blocks stop cleanly at stair ends).
- `build_doorway`: Solid `Y = 0` overhead lintel (`opening_height = 240 cm` clear above `Z_floor` for `180 cm` capsule clearance) + recessed `NoCollision` back jambs and trim cap (`Y = -110..-135`) so the `+Y` camera view of player and doorway blocks is unobstructed.
- `build_enclosed_wall_stairwell` (`AWallStairwellActor` + cutaway slit facade):
  - **Configurable Properties (`AWallStairwellActor`):** `TopExitLocalOffset` (default `(-300, 0, +345)`), `InteriorDepthY` (`-65.0 cm`), `TraversalSpeed` (`250.0 cm/s`), `EntryTriggerExtent` (`(50, 80, 95)` cm), `bAllowDescendFromTop` (`true`). Exposed getters: `GetBottomThresholdWorld()`, `GetTopThresholdWorld()`, `IsActorAtBottomEntry()`, `IsActorAtTopEntry()`.
  - **Restrictions & Gameplay Plane Safety:** `A`/`D` walking passes doorways freely. `W` (`IA_WallStairwellUp`) at `BottomTrigger` or `S` (`IA_WallStairwellDown`) at `TopTrigger` requires grounded state (`IsMovingOnGround()`), not in `Tab` Overview, and not already traversing. Entering calls `UManipulationComponent::ReleaseHeldBlock()` (no carrying Green crates up wall stairs), sets `SetManipulationLocked(true)`, locks `A/D`, `Space`, and `Tab`, disables collision briefly for the 4-point continuous walk (`Entry -> (BottomX, InteriorDepthY) -> (TopX, InteriorDepthY) -> UpperExit (Y=0)`) behind the `NoCollision` cutaway slit facade, then restores collision, calls `ApplyPlaneConstraintAndSnap()` (`FixedPlaneY = 0`), sets `MOVE_Walking`, and unlocks manipulation.
  - **Off-Plane Exploit Safeguard:** Wall-stairwell entry and exit doorways must always sit on clear authored threshold platforms and never overlap locked puzzle barriers or allow bypassing sealed routes via trigger edges; future room generation and solver abstractions must validate entry/exit clearance before committing a room recipe.
- `build_pillar` & `build_recess_bay` (`Y <= -100`, strictly `NoCollision`): Structural pilasters, wall recesses, skylights, and lower floor aprons (`Y = +90..+118`, `Z <= -6 cm`) providing 3D chamber depth without intercepting `ECC_Visibility` laser traces or character sweeps.

### Camera & Lighting Integration (`Content/Maps/L_ArchitecturePrototype.umap`)
- Reuses `ARoomCameraActor` (`FollowDistanceY = 1250 cm`, `FollowOffsetZ = 80 cm`, room bounds `X = -820..+920`, `Z = -60..+430`; `Tab` `RoomOverview` at `OverviewDistanceY = 3150 cm`, `OverviewMinX/MaxX = -550..+600`).
- Lighting uses `SkyAtmosphere` + `SkyLight` (`SLS_CAPTURED_SCENE`) + angled `DirectionalLight` shining through twin ceiling skylight cutouts (`[-960..-300]` and `[+140..+1020]`) + shadow-free fill lights.
- **Known Limitations:** Art style, stone masonry materials, lighting mood, HUD, and character visuals remain non-finalized placeholders. Green blocks remain platform-locked and cannot slide diagonally onto stair slopes. Future structured level automation remains deferred until approved after Sprint 1C.

---

## Sprint 1C Room Lifecycle, Snapshot Retry, Failure & Production UI Integration Contract

Status as of `2026-12-12` (`dev1/sprint1c-room-flow`): Sprint 1C room flow, entry snapshots, hazard failure triggers, configurable campaign progression (`L_ArchitecturePrototype` -> `L_PersistenceTest` 2-room vertical slice), single-pathway pause (`Esc`), in-place `R` retry, reason-bitmask manipulation lock events, stairwell UI events, Shipping-safe Slate fallback HUD (`UJamFallbackHUDWidget`), and configurable `GameplayHUDWidgetClass` are implemented and verified (`19/19` automation tests + `Win64 Shipping` compile & package cook).

### Implemented Sprint 1C Systems & Classes
- **`UJamRunSubsystem` (`Source/JamStarter/Public/Core/JamRunSubsystem.h`):** Owns configurable `TArray<FRoomCampaignEntry> CampaignRooms` (never hardcoded to 7; defaults to `L_ArchitecturePrototype` -> `L_PersistenceTest`), `MainMenuMapName` (`NAME_None` until configured), room entry tuple/balance snapshots, lifecycle state (`ERoomLifecycleState`: `Playing`, `Paused`, `Failed`, `Completed`, `CampaignCompleted`), failure tracking (`ERoomFailureReason`: `None`, `FellOutOfBounds`, `HazardTriggered`, `Custom` — zero points alone never triggers failure), optional `bRequireConfirmationToAdvance` gate before `OpenLevel`, and all BlueprintAssignable lifecycle delegates.
- **`ARoomManager` (`Source/JamStarter/Public/World/RoomManager.h`):** Captures `FBlockEntrySnapshot` (`BlockId`, `InitialTransform`) regardless of actor `BeginPlay` order plus initial `PlayerStart`/pawn spawn transform, optionally checks `bEnableKillZFailure`/`KillZThreshold`, and performs deterministic in-place `RestoreEntrySnapshot()` on retry (`R` or UI).
- **`ARoomExitActor` (`Source/JamStarter/Public/World/RoomExitActor.h`):** Overlap doorway exit (`Arch_RoomExit`, `PT_RoomExit`) guarded once per attempt; awards optional `CompletionBonusPoints` once and invokes `OpenLevel` (or fires `CampaignCompleted` on the final configured room).
- **`ARoomHazardVolume` (`Source/JamStarter/Public/World/RoomHazardVolume.h`):** Pit/hazard overlap volume (`Arch_Hazard_KillFloor`, `PT_Hazard_TestPad`) invoking `TriggerRoomFailure`.
- **`UManipulationComponent` & `AJamPuzzleCharacter`:** Independent `EManipulationLockReason` bitmask (`CameraOverview`, `WallStairwell`, `Paused`, `RoomFailed`, `RoomTransition`, `CampaignComplete`, `External`) driving `OnManipulationLockChanged(bool)` only when effective lock transitions, plus `OnWallStairwellHintChanged(FString)` / `OnWallStairwellTraversalChanged(bool)` emitted strictly on state changes.
- **`AJamPuzzlePlayerController` & `UJamFallbackHUDWidget` (`Source/JamStarter/Public/UI/JamFallbackHUDWidget.h`):** Single authoritative pause owner (`SetPause`), `IA_Pause` (`Esc`, `bTriggerWhenPaused=true`), `IA_RetryRoom` (`R`, `bTriggerWhenPaused=false`), `FInputModeGameAndUI` modal management, and `TSubclassOf<UUserWidget> GameplayHUDWidgetClass` spawning one local HUD per player cleanly across possession, retry, and `OpenLevel` (falling back to `UJamFallbackHUDWidget` when unassigned).

### Production UI Integration Contract Additions (Consumed by `Content/UI/**`)
- **Configurable Property (`BP_JamPuzzlePlayerController` Class Defaults):** Assign `GameplayHUDWidgetClass` to `WBP_GameHUD` (`AJamPuzzlePlayerController::GetGameplayHUDWidget()`).
- **Controller Delegates & Controls:** `OnPauseStateChanged(bool bIsPaused)`, `OnControlledPawnReady(AJamPuzzleCharacter* PuzzleCharacter)`, `RequestPauseGame()`, `RequestResumeGame()`, `TogglePauseGame()`, `RequestRetryRoom()`, `IsGamePausedState()`, `IsGameplayInputBlocked()`.
- **Subsystem Metadata & Flow:** `GetCurrentRoomIndex()`, `GetCurrentRoomNumber()`, `GetTotalRoomCount()`, `GetCurrentRoomId()`, `GetCurrentRoomDisplayName()`, `GetCurrentRoomObjective()`, `GetPointsSpentInCurrentRoom()`, `GetRoomLifecycleState()`, `GetLastFailureReason()`, `GetLastFailureMessage()`, `IsPaused()`, `IsRoomFailed()`, `IsRoomCompleted()`, `IsCampaignCompleted()`, `HasMainMenuMap()`, `ShouldRequireConfirmationToAdvance()`, `StartNewRun(bool)`, `ReplayCampaign()`, `ReturnToMainMenu()`, `RequestPause()`, `RequestResume()`, `TogglePause()`, `RequestRetryCurrentRoom()`, `AdvanceFromCompletedRoom()`, `RequestTutorialMessage(FName, const FText&, float)`, `ClearTutorialMessage(FName)`, `HasActiveTutorialMessage()`, `GetActiveTutorialMessageId()`, `GetActiveTutorialMessageText()`.
- **Subsystem Lifecycle, Economy & Tutorial Delegates:** `OnRoomEntered`, `OnRoomCompleted`, `OnRoomRetried`, `OnRoomFailureOccurred`, `OnCampaignCompleted`, `OnRoomLifecycleStateChanged`, `OnPauseStateChanged`, `OnRoomPointsSpentChanged(int32 OldSpentInRoom, int32 NewSpentInRoom)`, `OnManipulationCommitted(const FManipulationCommittedInfo& CommittedInfo)`, `OnTutorialMessageRequested(FName MessageId, const FText& MessageText, float DisplayDurationSeconds)`, `OnTutorialMessageCleared(FName MessageId)`.
- **Manipulation & Stairwell Getters/Delegates:** `UManipulationComponent::OnManipulationLockChanged(bool bIsLocked)`, `AJamPuzzleCharacter::OnWallStairwellHintChanged(FString NewHintText)`, `AJamPuzzleCharacter::OnWallStairwellTraversalChanged(bool bIsTraversing)`, `AJamPuzzleCharacter::GetWallStairwellPromptState()` (`FWallStairwellPromptState`), `AJamPuzzleCharacter::GetWallStairwellPromptWorldLocation()`, `AJamPuzzleCharacter::OnWallStairwellPromptStateChanged(const FWallStairwellPromptState& PromptState)`.
