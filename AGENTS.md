# Shared AI Agent Instructions (`GameJam-2026` / `Small Beginnings`)

These rules apply to **all AI coding assistants** used in this repository.

---

## 1. Engine, Target & Pre-Jam Scope

- **Engine Version:** **Unreal Engine 5.7.4** exclusively (`BuildSettingsVersion.V6`, `EngineIncludeOrderVersion.Unreal5_7`). Never fabricate UE APIs or plugins; inspect actual headers and project files first.
- **Target Platform:** Windows PC (keep assets, materials, and rendering within a **4 GB VRAM / 16 GB RAM** budget for reliable packaged builds).
- **Pre-Jam Constraint:** Do **not** implement theme-specific gameplay, story, or content before the official game jam theme and rules are announced.

---

## 2. Human Ownership & Agent Roles

- **Humans own game design, scope, architecture approvals, and final integration.** Never make unilateral design decisions or rewrite unrelated systems.
- **Karthik Veeranala (Solo Developer — Lead):** Owns all game design, core gameplay architecture, UI, maps, art integration, audio, technical decisions, and packaging (`Source/**`, `Config/**`, `*.uproject`, `Content/**`).
- **AI Agent Discipline:**
  - Both feature work and art/UI tasks must respect established interfaces and run inside the single consolidated `JamStarter` repository on task branches.
  - Never assume an agent has reviewed or approved work unless the human explicitly provides that confirmation.

---

## 3. Mandatory Pre-Implementation Gate (Major Tasks)

Before implementing any substantial task (architecture, gameplay systems, C++ classes, AI, physics, Enhanced Input, UI architecture, or project/build configuration), the agent **must explain**:

1. **What** is being implemented.
2. **Why** the game needs it.
3. **How** it works technically in Unreal Engine 5.7.4.
4. **Affected files, classes, and dependencies** (plus any `Build.cs` / module changes).
5. **Manual acceptance tests** the developer can run to verify it works.

Wait for human approval before modifying files on major tasks.

---

## 4. Ownership, Interfaces & Binary Asset Safety

- **Respect task ownership:** Do not modify files outside your developer's assigned scope without explicit team agreement.
- **Respect agreed system interfaces:** Communicate C++/Blueprint interface contracts before changing signatures, tags, or data assets used by the other developer.
- **Never overwrite another developer's work:** Unreal `.uasset` and `.umap` files are binary and **cannot be merged by Git**. Never edit a shared level or Blueprint concurrently.
- **Save & close Unreal Editor** before committing binary assets, and run **Fix Up Redirectors in Folder** after moving or renaming any asset.

---

## 5. Git & Repository Hygiene

- Work on **task-specific branches** (e.g., `dev1/<feature>`). Never force-push or rewrite `main` history.
- **Never commit:** `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `Build/`, `.vs/`, packaged builds, raw asset archives, API keys, tokens, or credentials.
- Every implementation summary must list modified files and **manual acceptance tests** (Editor/PIE and, when relevant, packaged build checks).

---

## 6. Recommended First Reads

1. `README.md`
2. `AGENTS.md`
3. `Docs/Project_Status.md`
4. `Docs/Technical_Overview.md`
5. `Docs/Git_Workflow.md`
6. `Docs/Submission_Facts.md`
