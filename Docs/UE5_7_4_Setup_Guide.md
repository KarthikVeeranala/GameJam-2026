# Unreal Engine 5.7.4 Starter Setup Guide (`JamStarter`)

This document describes the clean, verified **UE 5.7.4** starter project configuration for Windows PC development.

---

## 1. Engine & Toolchain Standardization

- **Engine Version:** Unreal Engine **5.7.4** (`"EngineAssociation": "5.7"`, Changelist `51494982`).
  - Both developers must use **UE 5.7.4** (do not open or convert with `5.6.x` or another `5.7.x` patch).
- **C++ Compiler & SDK:** Visual Studio 2022 with the **Game development with C++** workload (**MSVC `v143`** toolset) + **Windows 10/11 SDK (`10.0.22621.0` or newer)**.
- **Template Base:** Hybrid C++ + Blueprint project (`BuildSettingsVersion.V6`, `EngineIncludeOrderVersion.Unreal5_7`).
- **Pre-enabled Modules & Plugins:**
  - C++ modules: `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`
  - Plugins: `EnhancedInput` (built-in default), `ModelingToolsEditorMode` (Editor-only); `AndroidFileServer` explicitly disabled (`Enabled: false`) for our Windows PC target.
- **Starter Content:** Intentionally omitted to keep repository and packaged builds lean. Pull assets selectively from Fab, Kenney, Poly Haven, ambientCG, Freesound, or Sonniss after theme lock.

---

## 2. Project Configuration & 4 GB VRAM Scalability Defaults

| File | Purpose | Key Settings |
|---|---|---|
| `JamStarter.uproject` | Project descriptor | `EngineAssociation: "5.7"`, `JamStarter` Runtime module, `AndroidFileServer` disabled |
| `Config/DefaultEngine.ini` | Maps, Renderer, Windows RHI/Audio | Startup/Default map `/Game/Levels/Blank_Empty`, `GlobalDefaultGameMode=/Script/JamStarter.JamStarterGameModeBase`, `DefaultGraphicsRHI=DX12` (`PCD3D_SM6` + `PCD3D_SM5` fallback), `r.Streaming.PoolSize=800`, `AndroidFileServerRuntimeSettings` disabled (`bEnablePlugin=False`, `bAllowNetworkConnection=False`, `SecurityToken=`) |
| `Config/DefaultDeviceProfiles.ini` | Hardware-safe scalability defaults | `[Windows DeviceProfile]` sets `sg.ViewDistanceQuality=2`, `sg.AntiAliasingQuality=2`, `sg.ShadowQuality=1`, `sg.GlobalIlluminationQuality=1`, `sg.ReflectionQuality=1`, `sg.PostProcessQuality=2`, `sg.TextureQuality=2`, `sg.EffectsQuality=2`, `sg.FoliageQuality=1`, `sg.ShadingQuality=2`, `t.MaxFPS=60` |
| `Config/DefaultInput.ini` | Enhanced Input defaults | `EnhancedPlayerInput`, `EnhancedInputComponent`, `bEnableMouseSmoothing=False` |
| `Config/DefaultGame.ini` | General project metadata | `ProjectName=JamStarter`, `bAllowWindowResize=True` |
| `Config/DefaultEditor.ini` | Editor background behavior | `bEnableCPUThrottleWhenInBackground=True` |

> **If VRAM gets tight during the jam:** In `Config/DefaultEngine.ini`, switching `r.DynamicGlobalIlluminationMethod=0` (disables Lumen GI) and `r.Shadow.Virtual.Enable=0` (uses standard shadow maps instead of Virtual Shadow Maps) provides a substantial FPS and VRAM boost on 4 GB GPUs.

---

## 3. Recommended Content Folder Layout (Create After Theme Lock)

```text
Content/
  Core/         (Developer 1: GameMode, Player, Controllers, Interfaces, Input Actions)
  Maps/         (Developer 2: L_Main, L_MainMenu; Developer 1: L_GameplayTest)
  UI/           (Developer 2: WBP_HUD, WBP_MainMenu, WBP_PauseMenu, Fonts, Icons)
  Art/          (Developer 2: Meshes, Materials, Textures)
  Audio/        (Developer 2: SFX, Music, SoundCues)
  VFX/          (Shared: Niagara systems)
```

---

## 4. Packaging a Windows Build (`Shipping` or `Development`)

Always archive packaged builds **outside** the Git repository (e.g., to a separate builds directory or secondary drive so generated builds are never committed).

- **In Editor:** `Platforms → Windows → Package Project` → choose an external output folder outside the repository.
- **Via CLI (`RunUAT.bat`):**
  ```powershell
  & "<UE_5.7_PATH>\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun `
    -project="<REPO_PATH>\JamStarter.uproject" `
    -noP4 -platform=Win64 -clientconfig=Development -serverconfig=Development `
    -cook -allmaps -build -stage -pak -archive `
    -archivedirectory="<EXTERNAL_BUILDS_DIR>\JamStarter_Verify"
  ```
- **Tip for final jam submission:** Use `-clientconfig=Shipping` (and enable **Full Rebuild** / **Include Prerequisites** if target judges' PCs may lack VC++ runtime).
