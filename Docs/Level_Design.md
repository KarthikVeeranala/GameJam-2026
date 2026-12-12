# Small Beginnings — Living Level Design

2026-12-11 | Seven candidate room briefs; no room is implemented or validated. Illustrated starting sketches: [GDD v0.8, pp. 8–15](Small_Beginnings_GDD_v0.8.pdf). Current rules: [Game Design](Game_Design.md). Mathematical and editor construction contracts: [Technical Architecture](Technical_Architecture.md).

## Human-owned production workflow
1. Both developers sketch and agree puzzle objective, topology, learning beat, intended action sequence and failure/recovery. Humans approve final design; automation cannot invent layouts or substitute puzzle logic.
2. Specify a deterministic room recipe: stable room ID/revision, map owner, X/Z layout with fixed Y, permanent surfaces, spawn/exit, each block ID/group/size/transform, accessible handles, checkpoint(s), gates/carriers if required, intended route, hazards and exit state alternatives. Sketch colors illustrative only; inherited groups never overwritten.
3. Offline validation: identify legal actions, reachable entry states/balances, minimum costs and alternate exit tuples; model LOS, range, movement regions, actual measured jump limits and discrete placement/timing. Save witness and failure cases. Revise human recipe if unsolvable or unintended bypass.
4. After recipe approval and approved tooling, editor automation assembles exactly that recipe in an owned Unreal map. Review dry-run, actor count/IDs, locations, bounds, groups, no extra bridges, no unrelated changes. Repeat generation to check idempotence; preserve manual dressing.
5. Human inspects camera, navigation, collisions, timings, HUD and plays model witness plus alternatives in PIE. Compare observed cost/exit tuple with model. If mismatch, revise model or recipe with human approval; do not call a room verified from numerical search alone.
6. Record evidence, review and commit LFS map separately from other developer's assets. No runtime procedural puzzle generation. Manual placement is fallback using the same approved recipe.

## Candidate sequence
| Room | Learning / intended route | Candidate changes (not minima) | Required validation |
|---|---|---|---|
| 1 First contact | Small accessible X → blue; cross linked distant X bridge. New run N/N/N, only X present. | 1 | Gap beyond measured jump; reachable handle; no checkpoint |
| 2 The consequence | X red if needed, remove X wall; first T neutral → red, remove T wall. | 1–2 on first run | Walls taller than jump; independent same-color groups; no checkpoint |
| 3 Reposition | First O neutral → green; move single bridge into gap, O blue, cross. X/T persist. | 2 | Destination ghost is not a second block; grab/release range and LOS; no checkpoint |
| 4 Remote connection | Near T handle → blue distant bridge; cross; O red, remove exit wall. | 0–2 | Bridge outside direct range, O target from safe landing; checkpoint after crossing |
| 5 Contradiction | X blue bridge, land on permanent floor, X red, remove same-group wall. | 1–2 | Switching early removes support; cannot bypass gap; checkpoint on landing |
| 6 Timing window | T/O blue as needed; cross/ride authored carrier, X red on landing within gate window. | 0–3 | Generous window; timer reset; carrier not green drag; checkpoint before timing; gate logic open |
| 7 Mastery | X blue cross, X red wall on middle ledge; O green move then O blue cross; T red final wall. | 3–5 | Safe start/middle ledges, checkpoints at middle and before last wall; alternatives only after main route |

GDD estimates up to 17 changes before bonuses; not verified optimum or starting budget. T first appears room 2, O room 3. Test reachable inherited states with sufficient resources; do not silently normalize a tuple. Optional detours/timing extensions only if validated. If schedule slips, simplify room 6 and 7 before sacrificing core gameplay and retry.

## Greybox and evidence
Start isolated gym: permanent floor/ledges/pit, LOS wall, three group placeholders; 100 cm provisional grid and 500 cm provisional direct range; measure reliable jump and camera framing first. Safe starting ledge, readable symbols, permanent landing before state switches. Dev 1 owns test gym, core block contract and movement metrics; Dev 2 owns assigned playable maps, not shared core assets. Build rooms 1–3 only after core contract is shared, 4–7 after checkpoints/timing.
Each room has one living recipe (extend this file or link approved data once format exists), not separate conflicting designs.
| Evidence field | Required record |
|---|---|
| Design | Room/revision, owner, human approval, geometry/recipe reference |
| Model | Entry tuple/balance, ordered witness, exit tuple/balance, cost/reward, alternatives, failure cases, abstraction limitations |
| Editor | Map/revision, generation input/tool version, dry-run and actor checks, idempotence, no unrelated edits |
| PIE | Build/commit, witness replay result, actual cost and exit state, collisions/LOS/timing/retry, tester and date |
| Status | Draft → human approved → model validated → constructed → PIE verified; blockers and next action |

Current room recipes are all **draft**; no model or editor generator exists at audited baseline. Record actual minimum costs and route evidence only when obtained.

## Sprint 1B.5 Architectural Direction & Prototype Room (`L_ArchitecturePrototype`)

- **Direction:** Future rooms are authored as connected 3D architectural puzzle chambers (`Y = 0` gameplay lane, `Y <= -100` `NoCollision` recessed walls/pilasters/skylights) using staircases (`20×40 cm` treads over `26.57°` ramps), terraces, sunken courts, framed doorways (`240 cm` vertical opening), and LOS baffles rather than floating boxes in empty space. Final textures, lighting style, HUD, and character art remain un-locked.
- **Prototype Map (`Content/Maps/L_ArchitecturePrototype.umap`, ~2680 cm interior span):** Not a mathematically validated campaign room; built via `Scripts/setup_sprint1b5_architecture.py` (86 organized actors across Outliner folders `01_GameplayGeometry`, `02_Staircases`, `03_PuzzleBlocks`, `04_VisualDepthArchitecture`, `05_LightingAndCamera`) to validate spatial traversal and Sprint 1B gameplay integration:
  - **Intended demonstration route:** Descend `Stair_LeftGallery` (`Z = +120 -> 0`) -> turn `X -> Blue` via small `Arch_X_Control` (`(-560, 0, 40)`) -> cross linked `Arch_X_Bridge` (`(-180, 0, -25)`) beneath `Perm_OverheadLOSBaffle_Center` (`Z = +200..+560` blocks arc-jump shortcuts) -> ascend `Stair_CenterRight` (`Z = 0 -> +120`) to the `100 cm` flat landing (`X = 460..560`) -> turn `Triangle -> Red` (`Arch_T_DoorBarrier` + recessed sibling `Arch_T_RecessSibling`) and break only `Arch_T_DoorBarrier` inside `Door_MidRight` -> turn `Circle -> Green` (`Arch_O_PushCrate` + upper shelf sibling `Arch_O_UpperSibling`), push/pull along `Z = +120` terrace up to `X = +1000..+1080`, then switch `Circle -> Blue` to climb the `140 cm` (`> 127.5 cm` jump height) step up to `Perm_Terrace_UpperDestination` (`Z = +260`).
  - **Optional elevation / wall stairwell route:** `Perm_Terrace_LeftEntry` (`Z = +120`), `WallStairwell_LeftUpper` (`AWallStairwellActor`: bottom threshold `(-660, 0, 0)` -> `TopExitLocalOffset = (-230, 0, +345)` emerging at top doorway `(-890, 0, +345)` on `Perm_Balcony_LeftUpper`, `InteriorDepthY = -65`, `TraversalSpeed = 250 cm/s`, `EntryTriggerExtent = (50, 80, 95)` cm; **`W`** ascends from bottom doorway, **`S`** descends when `bAllowDescendFromTop = true`), and `Perm_Shelf_TriangleRecess` / `Perm_Shelf_CircleUpper` showcase multi-elevation architecture and remote group propagation.
  - **Recovery route:** Sunken court floor (`Z = -200`) includes a `100 cm` step (`Perm_Step_SunkenRecoveryLeft` at `Z = -100`) on the **left** edge returning to `Z = 0` even while `X` is `Blue`, while the sheer `200 cm` right wall (`X = +20`) prevents bypassing the `X` bridge.
- **Mathematical Validation & Anti-Exploit Rules:**
  - Each `AWallStairwellActor` is modeled as an explicit directed graph edge `BottomThreshold -> TopThreshold` (plus `TopThreshold -> BottomThreshold` when `bAllowDescendFromTop = true`) requiring grounded entry, forcing `Green` crate drop prior to entry, and locking manipulation during traversal (`FixedPlaneY = 0` preserved before and after climb).
  - **Off-plane bypass guard:** Entry and exit `EntryTriggerExtent` boxes must remain unobstructed at authored openings and never straddle a sealed puzzle obstacle or allow reaching across a locked barrier without clearing its block/gate first.
  - Future room generators and offline solvers must also account for continuous `<= 44.77°` stair traversal edges, overhead jump-arc ceiling clearances (`Z_ceil`), `140 cm+` unjumpable elevation steps, `<= 300 cm` player-origin LOS rays through doorway lintels/baffles, and platform-bounded `Green` horizontal slide intervals.

## Future Level Builder Authoring Contract (Post-Sprint 1C Baseline)
Any future automated Level Builder / campaign generator targeting UE `5.7.4` must emit and wire:
1. Configurable `FRoomCampaignEntry` data (`MapName`, `RoomId`, `RoomDisplayName`, `RoomObjective`, `CompletionRewardPoints`) rather than fixed room-count assumptions.
2. One `ARoomManager` per map with matching `RoomId`, `RoomDisplayName`, `RoomObjective`, optional `bEnableKillZFailure`/`KillZThreshold`, and clean `PlayerStart` (`Y = 0`) for room-entry snapshot restoration (`FBlockEntrySnapshot` + exact entry tuple/balance on `R` retry).
3. Unique non-empty `BlockId` values on every `APropertyBlock` / `BP_PropertyBlock` with zero per-block authored color overrides.
4. `ARoomExitActor` completion trigger(s) and `ARoomHazardVolume` hazard/pit volumes (remembering zero manipulation points alone never causes failure).
5. Explicit `AWallStairwellActor` traversal connections (`TopExitLocalOffset`, threshold clearances) validated against bypass exploits.
6. Optional future tutorial trigger volumes calling `UJamRunSubsystem::RequestTutorialMessage` / `ClearTutorialMessage`.

---

## Sprint 1D Level Builder & Environmental Contract Additions

Production chambers using Sprint 1D mechanisms require explicit schema support for:
1. **Campaign Masking & Entry Tutorial (`FRoomCampaignEntry`):** `AllowedPropertiesMask` (`1=Red`, `2=Blue`, `4=Green`; e.g., `Level 0 = 2`, `Level 1 = 3`, `Level 2+ = 7`) and `EntryTutorialId` (`FName`, or `NAME_None`). Standalone technical test rooms may override via `ARoomManager` (`bOverrideAllowedProperties`, `AllowedPropertiesOverrideMask`).
2. **Property-Lockable Blocks (`APropertyBlock`):** Optional `bCanPermanentlyLockProperty` + `AllowedLockProperties` bitmask alongside unique `BlockId`, `Group`, `BlockDimensions`, and initial `FTransform`.
3. **Flush Pressure Plates (`APuzzlePressurePlate`):** `PlateId` (`FName`), `PlateMode` (`Hold`, `Latch`, `Timed`), `TimedDurationSeconds`, `PlateDimensions` (default `120 x 100 x 16 cm`). Floor slabs MUST be recessed around plate pockets (`top Z = PlateLocation.Z - PlateDimensions.Z`) so `PlateBaseCollider` top sits strictly flush with `FloorTopZ` (seamless horizontal push/pull across seams).
4. **Mechanisms (`AMechanicalGateActor`, Controlled `AWallStairwellActor`):**
   - `AMechanicalGateActor`: `GateDimensions` (`40 x 180 x 240 cm`), `OpenLiftHeight`, `OpenCloseSpeed`, `bStartOpen`, plus `MechanismReceiver` (`MechanismId`, `ConditionMode` `AllActive`/`AnyActive`, `InputPlateIds` / `InputPlates`, `bInvertOutput`). Doorways require overhead solid lintel clearance (`>= GateDimensions.Z + OpenLiftHeight` recommended) or non-blocking upper trim.
   - `AWallStairwellActor`: Optional `bRequireMechanismActivation = true` + `MechanismReceiver` wiring; active climbs always complete to `Y = 0` safely.
5. **Environmental Tutorial Triggers (`ATutorialTriggerVolume`):** `TutorialId` matching `UJamRunSubsystem::TutorialCatalog` + `TriggerExtent`.
6. **Technical Reference Gym:** Generated deterministically via `Scripts/setup_sprint1d_test_gym.py` -> `/Game/Maps/L_AdvancedMechanismsTest`.
7. **Green Gravity & Multi-Elevation Carry Rules:** Grounded `Green` cubes may be carried up/down ordinary `26.57 deg` staircases, carried through `[W]`/`[S]` wall stairwells, pushed off upper ledges onto lower floors or pressure plates, and jumped over directly.

---

## Sprint 2B.1 — Campaign Recipe, Validator & Deterministic Level Builder

- **Structured Recipes & Manifest:** `Campaign/campaign_manifest.json` + per-level recipes (`Campaign/L_Level00.json`, etc.) declare explicit `bounds`, `regions`, `floors`, `walls`, `staircases`, `wall_stairwells`, `doorways`, `blocks`, `plates`, `gates`, `hazards`, `tutorials`, `exit`, `architecture_decor`, and `walkthroughs`.
- **Exit Surface Convention:** `ARoomExitActor::ActorLocation.Z` sits flush on the floor surface (`ExitTrigger` automatically spans `[floor_z, floor_z + 220 cm]` via `SynchronizeComponents()`, so `L00_Exit` is authored at `(750, 0, 0)` rather than floating `Z=110`).
- **Limestone Presentation Standard (`Scripts/build_campaign_levels.py`):** Uses `/Game/Art/Materials/MI_Stone_*` world-space box-projected materials on functional `BlockAll` gameplay geometry (`01_GameplayGeometry`) and places `/Game/Art/Environment/Meshes/SM_Arch_*` (`Pillar`, `Balustrade`, `Archway`, `Doorframe`, `RecessFrame`) strictly with `NoCollision` in `04_VisualDepthArchitecture`.
- **Per-Level Verification Tracking:**
  - **`L_Level00` (`L00_TheBeginning`):** **Human-Playtested** + Math Model Verified (`Cost = 1`, `N/N/N -> B/N/N`, `Errors = 0`) + UE Physical PIE Verified (`JamStarter.Sprint2B.L00_TheBeginningVerification` passed; chasm fall failed safely inside chasm at `X = 358.0, Z = -302.7`, `R` retry restored spawn, `Blue` bridge completion reached `L00_Exit` at `X = 646.0, Z = 92.0` with `10` final points). Duplicate exit doorframe overlap cleaned up in Sprint 2B.2 (`L00_Decor_ExitArchway` only).
  - **`L_Level01` (`L01_SealedPassage`):** Math + UE Physical Verified (`Cost = 1`, `B/N/N -> B/R/N` on intended path, `Red|Blue` property mask, `+1` reward -> `10` pts). Lower/upper linked Triangle barriers `L01_T_BarrierA/B` (`100×180×200`) with permanent lintels (`200..360` and `600..780`), lower-to-upper cutaway `[W]` wall stairwell `L01_WallStairwell_A` (`(-550,0,0) -> (-1250,0,400)`), and inherited `L01_X_Bridge` across upper right chasm (`-400..+400`, `Z = 350`).
  - **`L_Level02` (`L02_TheMechanism`):** Math + UE Physical Verified (`Cost = 1`, `B/R/N -> B/R/G`, `Red|Blue|Green` unlocked, `+1` reward -> `10` pts). Contact-grab (`<= 25 cm`) `L02_C_Crate` (`-450,0,50`) pushed onto flush recessed Hold pocket `L02_P_HOLD` (`300,0,0`) unlocking `L02_WallStairwell_A` (`(900,0,0) -> (-900,0,400)`), jump-over grounded Green block, upper Latch plate `L02_P_LATCH` (`0,0,400`) opening `L02_Gate_Exit` (`leaf_center 750,0,520`, bottom-pivoted flush at `Z=400`) ahead of `L02_Exit` (`1050,0,400`), plus `Retry` full snapshot restoration. `L02_Exit` wired to `L_Level03`.
  - **`L_Level03` (`L03_TheContradiction`):** Math + UE Physical Verified (`Cost = 2`, `B/R/G -> B/R/G`, `+1` reward -> `9` pts). `L03_C_01` pushed onto `L03_P_HOLD` unlocks `L03_WallStairwell_A`; `L03_T_01` (`800×180×100`) turned Blue -> cross to `UpperRight` (with `LowerRight` starting at `X=650` -> `1050 cm` chasm preventing jump-drop bypass); `L03_T_02` flips Triangle Red; `[S]` `L03_WallStairwell_B`; shatter recessed `L03_T_03` (`1100,0,40` under `200..860` barrier wall); cross inherited Blue `L03_X_01` to `L03_Exit` (`2800,0,0`).
  - **`L_Level04` (`L04_PointOfNoReturn`):** Math + UE Physical Verified (`Cost = 2`, `B/R/G -> B/R/G`, `+1` reward -> `8` pts). `L04_T_Bridge` (`AllowedLockProperties=[Blue]`) locks Blue permanently when turned Blue (`Triangle->Red` on `L04_T_Control` keeps bridge Blue); `L04_Wall_UpperRightEnd` seals drop bypass beyond `L04_T_Barrier`; Workshop (`2880..3280, Z=600`) ceiling raised to `Z=960` (`360 cm` clear jump headroom); `L04_C_Crate` carried `-1500 cm` down 3 continuous `400×200` flights (`1680..2880`) onto `L04_P_TIMED` (`1480,0,0`, `12.0s`), opening flush `L04_Gate_Exit` (`-1000,0,400` bottom) for sprint return to `L04_Exit` (`-1400,0,400`).
  - **`L_Level05` (`L05_TheCounterweight`):** Math + UE Physical Verified (`Cost = 2`, `B/R/G -> G/B/G`, `+1` reward -> `7` pts). `L05_C_01` carried up 2 inclined flights (`-2600..-1800, Z=0->400`), `X -> Green`, cross-group chain push drops `L05_X_01` via real gravity off `X=0` onto `LowerReceiver` (`L05_P_HOLDB 70,0,0` + `L05_CatchWall 165..300`), `L05_C_01` placed on `L05_P_HOLDA (-90,0,400)` -> `AND` gate unlocks vertical stairwell (`-1450, 400 -> -1450, 800`), `L05_T_01 -> Blue` to `L05_Exit` (`450,0,800`).
