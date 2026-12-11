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
