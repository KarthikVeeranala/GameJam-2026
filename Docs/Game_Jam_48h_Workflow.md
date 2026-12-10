# 48-Hour Game Jam Production Workflow (2-Person Team)

> **Core Philosophy:** A small, finished, responsive, fun game beats an ambitious unfinished prototype 100% of the time. Target a **complete playable loop by Hour 12**, **feature lock by Hour 30**, and **packaged build testing by Hour 40**.

---

## 1. 30-Minute Theme Analysis Framework (Minutes 0–30)

1. **0–5 min — Unpack the Theme:** Write the theme on paper/whiteboard. List 5–10 literal meanings, 5 metaphors, and 5 verbs/actions associated with it.
2. **5–15 min — Rapid Brainstorming (Silent + Pitch):**
   - Each developer spends **5 minutes silently** sketching 3 ideas using: `[Camera/Genre] + [1-Sentence Core Verb] + [How Theme Drives Mechanics]`.
   - Spend **5 minutes pitching** all 6 ideas without criticizing yet.
3. **15–25 min — Concept Selection Matrix:** Score the top 3 ideas (1–5) on each criterion:

| Criterion (Weight) | Idea A | Idea B | Idea C |
|---|---|---|---|
| **Fun in 30 Seconds** (×2) — Is the core verb immediately satisfying? | | | |
| **Theme Fit** (×2) — Is the theme baked into gameplay, not just story/art? | | | |
| **48h Feasibility for 2 Devs** (×2) — Can we build the MVP in 12 hours? | | | |
| **Asset Availability** (×1) — Do Kenney / Poly Haven / Mixamo / Fab fit cleanly? | | | |
| **Risk / Complexity** (×1, higher = safer) — Minimal AI/physics edge cases? | | | |
| **Total** | | | |

4. **25–30 min — Lock Concept & Fill `Docs/Game_Design_Template.md`:** Pick the winner, cut everything not in the 30-second loop, and assign Hour 0–12 tasks.

---

## 2. Minimum Viable Gameplay (MVP) Checklist (Target: Hour 12)

Do **not** add polish, extra levels, or secondary mechanics until every box below works end-to-end:
- [ ] Player moves/controls cleanly with zero camera/input bugs
- [ ] Core interaction/mechanic works reliably
- [ ] Clear win condition AND clear fail/restart condition
- [ ] 1 complete graybox playable path from start → goal
- [ ] Basic HUD showing only essential feedback (e.g., health/timer/objective)
- [ ] Packaged test build runs outside the Editor (verify at Hour 18–24!)

---

## 3. Feature Prioritization Framework (MoSCoW + Cut Rule)

- **Must Have:** Required for the game to start, play, win, lose, and restart.
- **Should Have:** Audio feedback, juice/screen-shake/VFX, lighting mood, tutorial signposting.
- **Could Have:** Extra levels, extra enemy types, leaderboard/timer.
- **Won't Have:** Multiplayer, save files, inventory bloat, cutscenes, complex menus.
- **The 2-Hour Rule:** If any single feature takes >2 hours without working, simplify or cut it immediately.

---

## 4. 48-Hour Production Timeline & Split Responsibilities

| Phase | Hours | Developer 1 (Karthik — Lead: C++ / Core Systems) | Developer 2 (Teammate: Blueprints / UI / Level / QA) |
|---|---|---|---|
| **1. Ideation & Setup** | **0–2** | Theme analysis, GDD lock, branch from `JamStarter`, set up Enhanced Input & `GameMode` | Pull latest repo, confirm clean build/PIE, source initial CC0/Fab assets & audio |
| **2. First Playable Prototype** | **2–12** | Implement core player controller, primary mechanic, basic interaction interface, core game loop | Graybox Level 1 in `L_Main`, build Main Menu + HUD + Pause widgets, import base environment/UI assets |
| **3. Core Gameplay & Content** | **12–24** | Implement enemy/obstacle AI or puzzle logic, win/lose flow, juice (hitstop/camera/feedback), fix core bugs | Assemble Level 1/2 art dressing, lighting, audio cues/ambience, connect HUD bindings to GameMode/Player |
| **4. Early Package Smoke Test** | **24–26** | **Mandatory mid-jam Windows package build** + test on clean runtime; catch packaging/cook errors early! | Full playthrough QA checklist, log bugs & missing prompts/audio |
| **5. Polish, Audio & Iteration** | **26–34** | Tuning feel/difficulty, edge-case fixes, Niagara/material polish, performance check for 4 GB VRAM budget | Add sound effects, tutorial text/prompts, credits screen (`Docs/Licenses.md`), playtest every menu/button |
| **6. Feature Lock & Final Fix** | **34–40** | **FEATURE LOCK at Hour 34.** Bug fixes only. No new mechanics. Final integration & optimization. | Final level collision/lighting pass, verify Credits + Controls screen, regression playtest |
| **7. Packaging & Submission** | **40–46** | **Final Windows Shipping build**, zip executable, test on a clean folder/machine, upload build | Record 30–60s gameplay video, take 4–5 screenshots, write itch.io/submission page & credits |
| **8. Presentation & Buffer** | **46–48** | Demo prep, rest/buffer for upload hiccups | Pitch deck / live demo script |

---

## 5. Testing Checklist (Run Before Every Milestone & Final Build)

- [ ] **Fresh Launch:** Starts on Main Menu (`L_MainMenu` or menu overlay), not straight into debug state
- [ ] **Controls & Focus:** Mouse capture works in packaged build; `Esc` / Pause works cleanly
- [ ] **Full Loop:** Play → Win → Restart works; Play → Lose → Restart resets all variables/timers/actors cleanly
- [ ] **Audio:** Master/SFX/Music audible, no clipping, no missing sound assets
- [ ] **Collisions & Bounds:** Player cannot fall out of world or get stuck in geometry
- [ ] **Performance:** Holds steady FPS within a **4 GB VRAM / 16 GB RAM** budget without hitching
- [ ] **Packaged `.exe` Test:** Tested **outside Unreal Editor** in an external builds folder!

---

## 6. Final Presentation & Submission Checklist

- [ ] Packaged Windows `.zip` tested after extraction (not just from `Saved/`)
- [ ] Short title + 2-sentence hook + exact controls listed on submission page
- [ ] 4–5 crisp screenshots + 30–60 second gameplay clip ready
- [ ] Credits & third-party asset attributions (`Docs/Licenses.md`) included in game Credits & submission page
- [ ] Live 2-minute demo path rehearsed (show core hook within first 15 seconds!)
