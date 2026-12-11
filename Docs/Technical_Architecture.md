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

## Gates (Sprint 1A automated verified; interactive PIE pending)
A: compile, plane movement, camera, group independence, persistence, generated Sprint 1A assets & cross-map travel automated verified; interactive human PIE playtest pending. B: preview/cancel/no-op, direct LOS/range, individual red destruction, non-blue support loss, green swept motion. C: one room end-to-end, retry, exact debit, map transition, package smoke. D: rooms 1–3 then 4–7, checkpoints/timing, route evidence and editor construction equivalence. E: feature lock, complete packaged playthrough, clean exit and performance.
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
| Camera | `ARoomCameraActor` | `Source/JamStarter/Public/World/RoomCameraActor.h` | Fixed side-on camera (`+Y` facing `-Y`, `Yaw = -90`, `+X` right, `+Z` up). Perspective (`PerspectiveFOV = 45.0`) or Orthographic (`RoomOrthoWidth`). |
| Movement | `UJamCharacterMovementComponent` | `Source/JamStarter/Public/Player/JamCharacterMovementComponent.h` | Enforces `Y = 0` plane (`FixedPlaneY = 0.0f`); provisional `JumpZVelocity = 500.0f`, `AirControl = 0.05` (default), `FloorRestingEdgeSlideSpeed = 350.0f`. |
| Character | `AJamPuzzleCharacter` / `BP_JamPuzzleCharacter` | `Content/Core/Blueprints/BP_JamPuzzleCharacter` | `42 cm` radius / `90 cm` half-height (`84 cm` width, `180 cm` height). Configured with `MoveAction = IA_Move`, `JumpAction = IA_Jump`. |
| Controller | `AJamPuzzlePlayerController` / `BP_JamPuzzlePlayerController` | `Content/Core/Blueprints/BP_JamPuzzlePlayerController` | Assigns `DefaultMappingContext = IMC_JamPuzzle`, locks view target to `ARoomCameraActor`, `bAutoManageActiveCameraTarget = false`. Non-shipping debug keys: `1/2/3`, `Tab`, `M` (+ on-screen debug HUD overlay). |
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
   - Measured in `JamStarter.Sprint1A.A1_MovementPlaneCameraAndJump`: Max jump height `127.5 cm` (lands cleanly onto `100 cm` platforms; blocked by `200 cm` walls from ground), stationary horizontal jump reach `48.2 cm`, running horizontal jump reach `566.7 cm`, `FinalY = 0.000`. Metrics remain provisional pending interactive PIE sign-off.
