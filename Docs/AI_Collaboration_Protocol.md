# AI Collaboration Protocol

---

## 1. Documentation Source of Truth

- **Repository Shared Docs (`README.md`, `AGENTS.md`, `Docs/`):** Authoritative source of truth for team-wide technical standards, task ownership, Git workflow, and AI collaboration rules.
- **Local Workspace Docs:** Individual machine readiness reports and private AI review histories remain local to each developer's personal workspace and are not committed to Git.

---

## 2. Roles, Scope & Authority

- **Human Decision-Makers:** Karthik (Developer 1, Lead) owns core gameplay architecture, technical decisions, and integration. Developer 2 owns assigned UI, level assembly, asset import, audio, and supporting gameplay tasks. Humans make all design and integration approvals.
- **AI Implementation Agents:** Both developers may use an AI implementation agent **strictly within their own assigned task scope** (`Source/`, `Config/`, `Content/Core/` for Developer 1; `Content/UI/`, `Content/Maps/`, `Content/Art/`, `Content/Audio/` for Developer 2).
- **Karthik's AI Workflow — ownership transfer (2026-12-13):** Karthik explicitly promoted **OpenCode** to **primary implementation agent** for `JamStarter_Presentation`. Antigravity formally released workspace ownership and the subsequent Astra/Codex session stopped. OpenCode is authorized to modify the presentation project, create Unreal assets, compile and test, package Windows builds, and commit and push verified milestones. No concurrent implementation agent may modify the same files or binary assets. Human design authority and all other technical safeguards remain unchanged.
- **Parallel cinematic ownership (2026-12-13 update):** OpenCode remains the **exclusive implementation owner** of `C:\GAMEJAM_2026\Projects\JamStarter_Presentation` and `dev1/presentation-p1`. Antigravity independently owns reusable cinematic systems and narrative sequences only in `C:\GAMEJAM_2026\Projects\JamStarter_Cinematics` on `dev1/cinematics-experience`. Do not duplicate cinematic work or modify the other worktree. Coordinate before resource-intensive Unreal compilation, editor or packaging processes.
- **Strict Rules:**
  - Never have multiple agents modify the same files or binary `.uasset`/`.umap` assets.
  - Never assume an agent or reviewer has verified or approved work unless explicitly provided.
  - Never automatically adopt or dismiss review feedback without verifying against UE 5.7.4 headers and actual project files.

---

## 3. Mandatory Pre-Implementation Gate (For Major Tasks)

Applies to **architecture, gameplay systems, C++, AI, physics, Enhanced Input, UI architecture, or project/build configuration** (skip for trivial edits):

1. **Explain what** is being implemented and **why** the game needs it.
2. **Explain how** it works technically in Unreal Engine 5.7.4.
3. **Identify affected files, classes, systems, and dependencies** (including `Build.cs` or agreed interfaces).
4. **Define manual acceptance tests** so the developer can verify the feature in Editor/PIE or packaged builds.
5. **Wait for human approval** (and any independent review Karthik requests from OpenCode) before modifying files.
6. **Implement** cleanly within owned scope and report modified files plus observed verification results.

---

## 4. Post-Implementation Reporting

After any substantial implementation, the AI agent must provide:
1. Summary of what changed
2. Exact list of modified/added files
3. Verification steps run and observed results
4. Remaining risks or unverified edge cases
5. Manual acceptance test steps for the human developer

---

## 5. Mandatory UE 5.7.4 Coding & Jam Rules

- Target **UE 5.7.4** exclusively (`BuildSettingsVersion.V6`, `EngineIncludeOrderVersion.Unreal5_7`).
- Inspect existing files before editing; never rewrite entire classes for small fixes.
- Provide complete C++ headers, macros, declarations, definitions, and `Build.cs` dependencies; provide exact node names and pin wiring for Blueprints.
- Optimize for **working playable gameplay**, **4 GB VRAM / 16 GB RAM stability**, and **reliable Windows packaging**—avoid overengineering, unnecessary plugins, and expensive rendering features.
- Do not introduce theme-specific gameplay before the official jam theme is announced.
- Never fabricate asset URLs, plugins, or UE APIs.
