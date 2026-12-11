# Decision History

Living log; 2026-12-11. Human owners retain final authority. This records rationale and provenance, not duplicate specifications. See [Game Design](Game_Design.md), [Architecture](Technical_Architecture.md), [Level Design](Level_Design.md), [Status](Project_Status.md).

| ID/date | Status / owner | Decision and rationale | Source / affected docs / evidence |
|---|---|---|---|
| D01 / Dec 10–11 | Existing / lead | UE 5.7.4 Windows starter, hybrid C++/BP, low-VRAM settings, no unnecessary plugins or pre-theme content | AGENTS, setup guide, commits 919c4eb, 1cf1122; baseline checks reported in status |
| D02 / Dec 10–11 | Existing / team | Task branches, humans approve, Antigravity lead implementer, OpenCode read-only; isolated binary ownership | aa4cb77, AGENTS, Git Workflow, AI Protocol |
| D03 / Dec 11 | Approved concept / lead | Fixed whole-room 2.5D puzzle; neutral and three exclusive properties; exactly X/T/O immutable independent groups with persistent state; local moves/destruction | GDD v0.8 pp. 1–6; Game Design; not runtime tested |
| D04 / Dec 11 | Baseline, tuning pending / lead | Global limited points, efficiency rewards, recovery and checkpoints targeted; no farming, no forced color resets | GDD pp. 6,15; Game Design; numbers/rollback UX open |
| D05 / Dec 11 | Candidates / team | Seven progressively harder rooms, timing and remote puzzles; simplify expansion before core | GDD pp. 8–14,17; Level Design; not validated |
| D06 / Dec 11 | Proposed engineering / lead | C++ authoritative persistent state and world-local actors; BP presentation; validate collision before dependent work | Architecture PDF v0.1; Technical Architecture; no implementation |
| D07 / Dec 11 | Approved approach / lead (current request) | Humans design and approve puzzles; offline mathematical validation; deterministic editor-time construction of authored room recipes, then human inspection/PIE; not runtime/procedural puzzle generation | Technical Architecture, Level Design; tooling/schema and exact APIs pending approval |
| D08 / Dec 11 | Documentation consolidation / lead request | Markdown living references with PDFs retained as historical illustrated snapshots; preserve workflow and status history | README and five living docs; docs-only branch |

Open decisions: see open items in Game Design; editor tool choice/schema, actor reconciliation method and actual UE API verification remain proposals, not authorized implementation.
For future decisions append ID/date, human owner, status (proposed/approved/superseded), rationale, source, affected files/interfaces and actual verification evidence. Link superseded entries rather than erase. Do not include private machine logs or AI review histories.
