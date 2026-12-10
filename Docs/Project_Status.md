# Project Status (Shared Team Baseline)

**Last Updated:** `2026-12-11`  
**Repository:** `https://github.com/KarthikVeeranala/GameJam-2026` (**PUBLIC** — read access is public, push access requires collaborator invite)  
**Documentation Policy:** This repository's `README.md`, `AGENTS.md`, and `Docs/` directory are the **shared source of truth** for team-wide decisions, workflow, and collaboration rules. Machine-specific environment logs remain local to each developer's private workspace.

---

## 1. Current Project Architecture

- **Project Type:** Clean, generic hybrid **C++ + Blueprint** Unreal starter project (`JamStarter`) — no theme-specific gameplay implemented yet.
- **Module Structure:** Single runtime module `JamStarter` (`Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`).
- **Target Platform & Scalability Baseline:** Windows PC (`Win64`), tuned for **4 GB VRAM / 16 GB RAM** compatibility via `Config/DefaultEngine.ini` (`r.Streaming.PoolSize=800`, DX12 SM6 + DX11 SM5 fallback, `AndroidFileServer` disabled) and `Config/DefaultDeviceProfiles.ini` (`sg.ShadowQuality=1`, `sg.GlobalIlluminationQuality=1`, `sg.ReflectionQuality=1`, `sg.FoliageQuality=1`, `sg.TextureQuality=2`, `t.MaxFPS=60`).

---

## 2. Unreal Engine Version & Required Toolchain

- **Unreal Engine:** **5.7.4** (`"EngineAssociation": "5.7"`, Changelist `51494982`) — standardized exclusively for both developers.
- **Compiler & Windows SDK:** Visual Studio 2022 (`Game development with C++`, **MSVC `v143`** toolset) + **Windows 10/11 SDK (`10.0.22621.0` or newer)**.
- **Version Control:** Git + **Git LFS** (`git lfs install` required before cloning).
- **Optional Art/Audio Tools:** Blender, Audacity.

---

## 3. Current Gameplay Systems

- None yet (pre-jam clean state). Includes `AJamStarterGameModeBase` (`AGameModeBase` subclass), `Content/Levels/Blank_Empty.umap` (Git LFS), and `EnhancedInput` defaults.

---

## 4. Key Repository Files

- `JamStarter.uproject` — Project descriptor (`UE 5.7`, `AndroidFileServer` disabled)
- `Source/JamStarter.Target.cs`, `Source/JamStarterEditor.Target.cs`, `Source/JamStarter/JamStarter.Build.cs`
- `Source/JamStarter/JamStarter.h/.cpp`, `Source/JamStarter/JamStarterGameModeBase.h/.cpp`
- `Config/Default*.ini` (`DefaultEngine.ini`, `DefaultDeviceProfiles.ini`, `DefaultInput.ini`, `DefaultGame.ini`, `DefaultEditor.ini`)
- `Content/Levels/Blank_Empty.umap`
- `.gitignore`, `.gitattributes`, `README.md`, `AGENTS.md`, `Docs/`

---

## 5. Completed Preparation & Baseline Checks

- Clean UE `5.7.4` C++ + Blueprint `JamStarter` created with hardware-safe scalability defaults.
- C++ compilation (`JamStarterEditor`), Unreal Editor launch, Blueprint subclassing, Enhanced Input loading, Play In Editor (PIE), and Windows (`Win64`) packaging verified on the lead developer's baseline.
- `AndroidFileServer` plugin and network file server disabled in `JamStarter.uproject` and `Config/DefaultEngine.ini` (with the auto-generated `SecurityToken` cleared) for our Windows PC target.
- Git + Git LFS repository initialized and synchronized with shared `README.md`, `AGENTS.md`, and `Docs/`.

---

## 6. Pending Verification & Onboarding Tasks

1. **Interactive Packaged Build Shutdown Check:** Manual `Alt+F4` / window-close test on the packaged `JamStarter.exe` build to confirm clean process exit.
2. **Developer 2 Onboarding & Clean-Clone Gate:**
   - Invite Developer 2 as a GitHub collaborator (public visibility provides read access only, not push access).
   - Confirm exact UE `5.7.4`, VS 2022 (`v143` C++ workload), Windows SDK (`10.0.22621.0`+), Git, and Git LFS (`git lfs install`) on Developer 2's machine.
   - Verify clean clone, LFS asset download (`Blank_Empty.umap`), C++ build, Editor launch, and PIE.
