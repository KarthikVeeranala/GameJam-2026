# Git, Git LFS & 2-Person Unreal Engine 5.7.4 Collaboration Guide

> **Golden Rule:** Git **cannot** merge Unreal binary files (`.uasset`, `.umap`). If two people edit the same Blueprint, Material, or Level simultaneously, one person's work will be overwritten or corrupted. Collaboration in Unreal is **ownership + file isolation**, not Git auto-merging.

---

## 1. Repository Visibility & Collaborator Access

- **Repository:** `https://github.com/KarthikVeeranala/GameJam-2026`
- **Current Visibility:** **PUBLIC** (intentional for teammate onboarding).
- **Important:** Public visibility grants **read-only clone access**, **not** push permissions. Developer 2 must still be invited as a repository collaborator (*Settings → Collaborators → Add people*) to push task branches.

---

## 2. Repository Configuration (Included in `JamStarter`)

### `.gitignore`
Excludes machine-generated and local-only Unreal/IDE folders so commits stay small and conflict-free:
- `/Binaries/`, `/Build/`, `/DerivedDataCache/`, `/Intermediate/`, `/Saved/`, `/Releases/`, `/LocalBuilds/`, `/Platforms/*/Saved/`
- `Plugins/**/Binaries/`, `Plugins/**/Intermediate/`, `Plugins/**/Saved/`, `Plugins/**/DerivedDataCache/` (so future plugin `Source/`, `Content/`, and `.uplugin` files are preserved)
- `.vs/`, `.vscode/`, `.idea/`, `*.sln`, `*.slnx`, `*.suo`, `*.pdb`, `*.obj`, `*.dll`, `*.exe`

### `.gitattributes` (Git LFS)
Tracks binary Unreal & source assets in LFS and normalizes line endings for C++/INI text files:
- **LFS:** `*.uasset`, `*.umap`, `*.fbx`, `*.obj`, `*.glb`, `*.gltf`, `*.blend`, `*.png`, `*.jpg`, `*.jpeg`, `*.tga`, `*.exr`, `*.hdr`, `*.psd`, `*.kra`, `*.wav`, `*.ogg`, `*.mp3`, `*.mp4`, `*.ttf`, `*.otf`
- **Text:** `*.h`, `*.cpp`, `*.cs`, `*.ini` (`eol=crlf`); `*.uproject`, `*.uplugin`, `*.json`, `*.md` (`eol=lf`)

> **Important Before Cloning:** Install **UE 5.7.4**, **Visual Studio 2022 (`Game development with C++` / `v143` toolset + Windows 10/11 SDK `10.0.22621.0`+)**, **Git**, and **Git LFS** (and run `git lfs install` once)! Otherwise `.uasset`/`.umap` files download as tiny 130-byte text pointers and C++ modules won't compile.
>
> **GitHub Free LFS Limits:** GitHub Free includes **10 GiB storage** and **10 GiB/month bandwidth** (max single file `2 GB`). Keep bulk raw asset downloads outside the Git repository and commit only assets actually imported into `Content/`.

---

## 3. How Two Developers Avoid Overwriting Each Other

### A. Strict Folder & Asset Ownership
| Owner | Owned Folders & Files | Responsibilities |
|---|---|---|
| **Developer 1 (Karthik — Lead)** | `Source/**`, `Config/**`, `*.uproject`, `Content/Core/**` (Player, GameMode, Interfaces, Base C++/BP classes) | Core gameplay architecture, technical decisions, C++ systems, input, AI, integration, builds |
| **Developer 2 (Teammate)** | `Content/UI/**` (UMG Widgets), `Content/Maps/**` (Level assembly), `Content/Art/**`, `Content/Audio/**` | UI/HUD, level dressing, imported meshes/materials/audio, assigned supporting gameplay, QA |

### B. Level Editing Isolation (Critical!)
1. **Use separate test and main maps** (or Sublevels / One File Per Actor if working on the same map):
   - **Developer 1** builds and tests mechanics in a test gym level (`Content/Maps/L_GameplayTest.umap`).
   - **Developer 2** builds the main playable level (`Content/Maps/L_Main.umap`) and places lighting, props, and triggers.
   - Never have both developers open and save `L_Main.umap` at the same time!
2. **Coordinate before touching shared files:** Message your teammate before opening `BP_Player`, `GM_Game`, `DefaultEngine.ini`, or `L_Main.umap`.
3. **Never move or rename assets without telling your teammate first**, and always run **Right-Click → Fix Up Redirectors in Folder** in Unreal before committing!

---

## 4. Practical Jam Branching & Backup Strategy

Keep Git simple for 48 hours:

1. **`main` branch (Always Runnable):**
   - Only merge/push working, compiled changes. Never push broken C++ or uncompiled Blueprints to `main`. Never force-push `main`.
2. **Task-specific feature branches:**
   - `dev1/<feature>` (e.g., `dev1/player-movement`, `dev1/enemy-ai`)
   - `dev2/<feature>` (e.g., `dev2/main-menu-ui`, `dev2/level-01-art`)
3. **Sync Cadence (Every 1–2 Hours):**
   ```powershell
   # 1. Save All in Unreal and close Unreal Editor so .uasset files aren't locked
   git status
   git add -A
   git commit -m "feat(ui): add pause menu widget and volume slider"
   git pull --rebase origin main   # or merge main into your feature branch
   git push origin <branch>
   ```
4. **Milestone Tags & Local Backups:**
   - Tag `v0.1-prototype`, `v0.2-core-loop`, `v0.3-feature-lock`, `v1.0-submission`.
   - Every 12 hours, archive a clean backup and packaged build outside the repository (on a secondary drive if available).

---

## 5. Developer 2 Clean-Clone & Environment Verification Procedure

Developer 2 must complete **all** steps below before jam day:
1. Accept the collaborator invite to `https://github.com/KarthikVeeranala/GameJam-2026`.
2. Verify **exact Unreal Engine `5.7.4`** is installed in Epic Games Launcher (not `5.6.x` or another `5.7.x` patch).
3. Verify **Visual Studio 2022** has **`Game development with C++` (`v143` toolset)** AND a **compatible Windows 10/11 SDK (`10.0.22621.0` or newer)** installed.
4. Install **Git** + **Git LFS** and run:
   ```powershell
   git lfs install
   ```
5. Clone into a short SSD path:
   ```powershell
   git clone https://github.com/KarthikVeeranala/GameJam-2026.git
   cd GameJam-2026
   git lfs ls-files
   ```
6. Verify **C++ compilation**, **Editor launch (`5.7.4`)**, and **PIE**:
   - Right-click `JamStarter.uproject` → **Generate Visual Studio project files**, then build `JamStarterEditor` (`Development Editor`, `Win64`) in Visual Studio 2022.
   - Confirm `Blank_Empty` opens without missing-module or LFS pointer errors, press **Play (`Alt + P`)** to verify **PIE**, stop PIE, close Editor, and verify `git status` is clean.

---

## 6. Emergency Recovery (If a Binary Conflict Happens)

If Git reports a conflict on `Content/.../Something.uasset`:
1. **Do NOT click "Resolve/Merge" in a text editor** — it corrupts the binary `.uasset`.
2. Pick one version explicitly:
   ```powershell
   # Keep teammate's version from incoming branch:
   git checkout --theirs Content/Path/To/Asset.uasset
   # OR keep your local version:
   git checkout --ours Content/Path/To/Asset.uasset
   ```
3. Re-open Unreal Editor, re-apply the smaller of the two edits manually, save, and commit.
