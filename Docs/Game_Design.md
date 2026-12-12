# Small Beginnings — Living Game Design

Status: approved concept baseline (GDD v0.8); implementation and level validation pending. Last updated: 2026-12-11. Working title pending. Historical illustrated reference: [GDD v0.8](Small_Beginnings_GDD_v0.8.pdf). This Markdown owns current gameplay rules; [Level Design](Level_Design.md) owns room recipes, [Architecture](Technical_Architecture.md) owns implementation contracts, [Decision History](Decision_History.md) records changes.

## Vision
Single-player Windows PC 2.5D puzzle platformer in UE 5.7.4. One small action changes distant linked objects and future rooms. Fixed whole-room camera; observation, planning and economy matter more than precision jumps. Target seven rooms, roughly 15–25 minutes first run (playtest target, not guarantee).
Loop: observe symbols and layout → plan → aim at reachable block → preview group effects and cost → confirm → traverse/interact → exit → carry points and state forward.

## Rules
| Property | Stable top support | Destroyable | Repositionable |
|---|---|---|---|
| Grey (neutral) | No | No | No |
| Red | No | Yes | No |
| Blue | Yes | No | No |
| Green | No | No | Yes |

All living blocks can be targeted. Proposed collision convention: all obstruct lateral travel; permanent non-puzzle geometry supports normal traversal. Grey is initial unassigned state, not a selectable fourth property. Red top contact destroys that instance and player falls; deliberate interaction (`E`) destroys individual targeted Red blocks. Blue-to-red/green removes support immediately. Green attaches (`E`) to a grounded player when resting on a supporting platform and slides horizontally left/right (`A`/`D`) along that platform (cannot leave platform edges or lift mid-air); movement persists after switching property. Destroyed instances stay absent until room retry or restoration to a snapshot before destruction.

Exactly three immutable groups: X, triangle (T), circle (O). Color is property, symbol is identity. A confirmed change affects every living member of one group, including distant ones; identical colors never merge groups. Destruction and movement are instance-local. Start N/N/N; new room instances inherit group state and points without authored color overrides. Local transforms/destruction reset on new room entry. No yellow property, combat, multiplayer, automatic learning or elaborate character art.

## Interaction
Inputs: A/D movement (or platform-constrained Push/Pull while attached to Green), W/S optional entry/descent inside enclosed wall stairwells (`AWallStairwellActor`, passing in front of doorways remains A/D player choice; releases held Green block and locks manipulation until emerging back on `Y=0`), Space jump, mouse aim, 1/2/3 select Red/Blue/Green, LMB confirm, E grab/release Green or break Red, Tab toggle Map Overview camera (+ mouse wheel horizontal pan with gameplay controls frozen), R retry (in-place entry snapshot restore), Esc pause (`bTriggerWhenPaused`). Direct target needs player-origin line of sight and range (`300 cm` provisional); propagation does not. Preview highlights living group members with current/selected state, symbol and cost. Cancel/no-op/invalid action costs zero. Camera uses close 2.5D follow framing (`FollowDistanceY = 1250 cm`) clamped to room bounds, with Tab Overview pull-back (`OverviewDistanceY = 3000–3200 cm`) for whole-room observation. Wall-stairwell doorways connect authored non-bypassable openings cleanly and must never shortcut past locked puzzle barriers. Use color plus permanent high-contrast symbols and clear HUD.

## Economy and recovery
Global points; one charge per successful group change, not per block. Prototype cost 1; physical movement/destruction free. Efficiency bonuses awarded once per successful room completion; no farming. Entry balance minus cost plus reward becomes next entry balance. Final starting points and bonus formula deferred until validated routes; show future-room hints so persistence is fair.
Zero points alone is not failure; exit may remain reachable. Manual retry always available, death and proven critical failures show failure UI. Rooms 1–3 restore entry state; rooms 4–7 target safe checkpoints restoring full captured state, not refilling resources. Full room retry remains available; earlier-room rollback is proposed for insufficient entry resources and must invalidate later rewards/progress. Confirm before discarding progress. No runtime general puzzle solver.

## Scope and authority
Humans design and approve each puzzle; offline mathematics checks it; editor automation constructs exactly the approved layout. See [Level Design](Level_Design.md). Candidate room sequences and numerical values are not verified solutions. Prioritize propagation, collision, retry and a complete vertical slice over timed gates or all seven rooms if time slips. No theme-specific implementation before organizer rules allow it. Open: title/narrative, final wall trigger, range, camera projection, movement dimensions, green placement, timing, checkpoint positions, rollback UX, economy and polish. Changes require human approval and decision-history entry.

---

## Sprint 1D — Approved Environmental & Progressive Rules (`dev1/sprint1d-environmental-mechanisms`)

- **Campaign Expansion Direction:** Prioritized jam campaign covers **Levels 0–7** (extended campaign **Levels 8–10** optional if time allows), pacing ~75% systemic puzzle solving / ~25% platforming across architectural chambers:
  - *Level 0:* Blue support & movement (`AllowedPropertiesMask = Blue`).
  - *Level 1:* Blue + Red deliberate destruction & retry (`AllowedPropertiesMask = Blue | Red`).
  - *Level 2+:* All three properties (`Blue | Red | Green`), introducing Green push/pull, Hold & Latch plates, and Mechanical Gates.
  - *Level 3+:* Multi-group remote consequences, upper/lower architectural galleries, and W/S wall stairwells.
  - *Level 4+:* Property Locking & Timed pressure plates (`AllowedPropertiesMask = All`).
- **Progressive Property Availability:** Rooms enforce explicit `AllowedPropertiesMask` bitflags (`FRoomCampaignEntry::AllowedPropertiesMask`, overridable on `ARoomManager`). Selecting a locked property is disabled; active selection auto-falls back along `Blue -> Red -> Green`. Independent of inherited group state.
- **Property Locking (`APropertyBlock`):** Authored blocks may opt in (`bCanPermanentlyLockProperty`, `AllowedLockProperties`). The first group transformation to an eligible property permanently locks that individual block instance (`bIsPropertyLocked = true`, `LockedProperty`). Subsequent group transformations still legally change the authoritative group and unlocked siblings (including when `0` unlocked blocks remain in-room, which still updates persistent state and costs `1` point), while locked blocks keep their locked property. Retry restores unlocked authored state.
- **Flush Pressure Plates (`APuzzlePressurePlate`):** Sit flush with adjacent floor height (`Z = 0` relative surface).
  - **Hold:** Green-only continuous occupancy (player never triggers).
  - **Latch:** One-way permanent-until-retry activation by either grounded player OR Green block.
  - **Timed:** Green-only discrete countdown (`TimedDurationSeconds`, frozen during pause/modal tutorials). Stationary initial Green conversion is allowed once; once consumed (by activation or expiry), physical departure beyond occupancy threshold is required to rearm (`Green -> Blue -> Green` without leaving does not rearm, and additional sitting Green blocks cannot refresh or auto-queue expiry).
- **Mechanical Gates & Controlled Stairwells:** `UJamMechanismReceiverComponent` supports `AND` (`AllActive`) / `OR` (`AnyActive`) plate wiring + optional output inversion. `AMechanicalGateActor` transitions `Closed` / `Opening` / `Open` / `Closing` / `ClosingBlocked` (blocking LOS when closed; safely deferring closure when doorway is occupied). `AWallStairwellActor` may gate entry via `bRequireMechanismActivation` while active traversals always complete cleanly back to `Y = 0`. *(Physically deployable staircases and moving platforms remain deferred.)*
- **Data-Driven Modal Tutorials:** `UJamRunSubsystem::TutorialCatalog` + `ATutorialTriggerVolume` trigger per-run once (`IntroducedTutorialIds`) with modal pause freeze, `[Esc]`/`Got It` dismissal, Pause Menu replay (returns cleanly to Pause Menu), and safe banner fallback until HUD modal widgets signal readiness.

- **Green Cube 2.5D Gravity, Ledge Drop-Offs, Stair/Stairwell Carry & Jump-Over (Sprint 1D Follow-Up):**
  - `Green` `APropertyBlock` instances simulate vertical 2.5D gravity (`-980 cm/s^2`, `MaxFallSpeedZ = 1800 cm/s`) when unsupported and tip cleanly off platform ledges when pushed past center (`Neutral`/`Blue`/`Red` remain spatially locked to preserve bridges and puzzle walls).
  - Grounded (non-falling) `Green` blocks enable `TopSupportCollider` and are excluded from `FloorRestingEdgeSlide`, allowing the player to jump onto and cleanly over `Green` blocks.
  - Held `Green` blocks are grabbed **purely by physical side-contact** (`<= 25 cm` capsule-to-face gap, no laser cursor required; character snaps flush `~2 cm` facing the cube for future push/pull animations), carried smoothly up and down ordinary ramp staircases (`26.57 deg`), auto-released past sheer cliff ledges, and carried through `[W]`/`[S]` `AWallStairwellActor` transitions without dropping at the doorway. Laser aiming (`300 cm`) remains active for `1/2/3 + LMB` property transforms and `E` destruction on `Red`.
  - **Multi-`Green` Joint Movement:** Pushing a held `Green` block into other grounded `Green` blocks (regardless of linked group `X`/`Triangle`/`Circle`) pushes the adjacent `Green` blocks forward together synchronously (allowing pushed front blocks to drop off ledges while held blocks remain supported), and moving a bottom `Green` block horizontally carries any stacked `Green` blocks resting atop it unless blocked overhead. Falling/tipping `Green` cubes pause safely above character capsules rather than embedding or launching the player.
  - Clearer room objectives, held-block carry hints, and concise `TutorialCatalog` wording reinforce core puzzle rules without spoilers.
