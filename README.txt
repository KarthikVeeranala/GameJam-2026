SMALL BEGINNINGS (v1.1.0 — Windows 64-bit)
"And still, we begin."

A systemic 2.5D architectural puzzle-platformer built in Unreal Engine 5.7.4,
originally created for Respawn Game Jam Hyderabad 2026 (Theme: SMALL BEGINNINGS).

--------------------------------------------------------------------------------
QUICK START & LAUNCH OPTIONS
--------------------------------------------------------------------------------
1. Extract the full ZIP archive into any folder before running. Do NOT launch
   directly from inside the compressed ZIP preview.
2. Double-click `JamStarter.exe` to start in DirectX 12 (default).
3. DirectX 11 / Lower-VRAM Fallback:
   If you experience GPU driver issues or run on older GPUs (4 GB VRAM or less),
   open Command Prompt / create a shortcut with `-dx11`:
     JamStarter.exe -dx11
4. Recommended in-game performance tuning:
   Open Settings -> Graphics Quality (`Low` or `Medium` disables Lumen GI &
   Reflections for cooler laptop thermals and lower VRAM usage; `Max FPS` defaults
   to 60 FPS and can be adjusted to 30 / 60 / 120 / Unlimited).

--------------------------------------------------------------------------------
SYSTEM REQUIREMENTS (TARGET PC BASELINE)
--------------------------------------------------------------------------------
- OS:       Windows 10 / 11 (64-bit)
- GPU:      DirectX 12 (SM6) or DirectX 11 (SM5 with `-dx11`), 4 GB+ VRAM
- RAM:      8 GB minimum, 16 GB recommended
- Storage:  ~600 MB extracted
- Network:  Offline single-player (no internet required)
- Runtime:  Microsoft Visual C++ 2015-2022 Redistributable (x64)
            (Bundled if needed at: Engine\Extras\Redist\en-us\vc_redist.x64.exe)

--------------------------------------------------------------------------------
CONTROLS
--------------------------------------------------------------------------------
  A / D           Move left / right (and push/pull grabbed Green cubes)
  Space           Jump / Advance or skip cinematic beat
  W / S           Ascend / descend cutaway stone wall stairwells
  Mouse           Aim hand-origin Resonance emitter (300 cm range, clear LOS)
  1 / 2 / 3       Select Red (Dissolution) / Blue (Stability) / Green (Mobility)
  Left Click      Transform targeted symbol group (X / Triangle / Circle) [1 pt]
  E               Shatter Red cube / Grab or release adjacent Green cube
  Tab             Toggle Overview Camera (Mouse Wheel / A-D pan, Ctrl+Wheel zoom)
  R               Retry current chamber cleanly from room-entry snapshot
  Esc             Pause menu (includes Free 3-Stage Hint System) / Close panels

--------------------------------------------------------------------------------
SAVE DATA LOCATION
--------------------------------------------------------------------------------
Campaign progress, settings, and best chamber spends are saved automatically to:
  %LocalAppData%\JamStarter\Saved\SaveGames\

--------------------------------------------------------------------------------
CREDITS, AI DISCLOSURE & LICENSES
--------------------------------------------------------------------------------
- Lead Developer (Design, Campaign, Code, Integration & v1.1.0): Karthik Veeranala
- Game Jam Collaborator (Initial Asset & UI Curation): Developer 2
- Generative AI Disclosure: Distant vista skybox texture `T_Bg_SanctuaryVista` was
  generated via Antigravity `image-generator` (Nano Banana). AI coding/research
  assistants assisted under human creative and engineering direction.
- Full third-party notices (CC BY 4.0 music & monuments, CC0 1.0, ISC, SIL OFL 1.1)
  are included in `THIRD_PARTY_LICENSES.txt` alongside this executable and on the
  in-game Credits & Licenses screen.
