# Developer 2 Quickstart: Beginner-Friendly Unreal Engine 5.7.4 Workflow

Welcome to Unreal Engine 5.7.4! You do **not** need to write C++ or understand the whole engine to contribute massively in 48 hours. Your focus is **Level Assembly, UI (UMG), Asset Importing, Audio, and Playtesting**.

---

## 1. Your 5 Core Rules (Stay Fast & Safe)

1. **Always Pull Before Opening Unreal:** Run `git pull` (and ensure Git LFS is installed) before launching the Editor.
2. **Save & Close Before Committing:** Always click **File → Save All (`Ctrl + Shift + S`)** and close Unreal Editor before `git commit` / `git push` so `.uasset` files aren't locked.
3. **Stay in Your Folders:** Work inside `Content/UI/`, `Content/Maps/`, `Content/Art/`, and `Content/Audio/`. Ask Developer 1 before editing `Content/Core/` or `Config/`.
4. **Never Rename/Move Assets Without Fixing Redirectors:** If you move/rename a folder or asset, immediately right-click the parent folder in Content Browser → **Fix Up Redirectors in Folder**.
5. **Keep Assets Lightweight:** Import **1K or 2K textures** (never 4K/8K unless it's a hero prop) and **`.wav` audio (16-bit, 48 kHz)** so a **4 GB VRAM** GPU budget stays fast.

---

## 2. Essential Unreal Editor Controls

| Action | Shortcut / Menu |
|---|---|
| Open Content Drawer | `Ctrl + Space` |
| Play in Editor (PIE) | `Alt + P` (`Esc` to stop) |
| Move / Rotate / Scale Tool | `W` / `E` / `R` |
| Focus Camera on Selected Object | `F` |
| Snap Move to Grid | Toggle Grid icon in top-right of Viewport (`10` or `50` units) |
| Viewport Camera Speed | Scroll Mouse Wheel while holding Right-Click |
| Save Everything | `Ctrl + Shift + S` |

---

## 3. Your 4 Main Workflows (Step-by-Step)

### A. Importing 3D Props & Environments (`.fbx` / `.glb`)
1. Open Content Drawer (`Ctrl + Space`) → go to `Content/Art/<Category>/`.
2. Click **Import** (or drag-and-drop `.fbx` / `.png` files into the folder).
3. For Static Meshes:
   - Leave **Generate Missing Collision** checked.
   - If scale looks 100× too small/large (common with Kenney/Blender), set **Import Uniform Scale** (`100.0` or `0.01`) and re-import.
4. Drag meshes from Content Drawer into the level viewport and snap (`W`/`E`/`R`).

### B. Creating a Material from ambientCG / Poly Haven Textures
1. Import `_Color`, `_NormalDX`, and `_Roughness` PNGs into `Content/Art/Materials/`.
2. Open the `_NormalDX` texture → ensure **Compression Settings = Normalmap** (UE usually detects it automatically).
3. Open `_Roughness` texture → **uncheck `sRGB`** (roughness is linear data, not color!).
4. Right-click in Content Browser → **Material** (`M_<Name>`).
5. Drag all 3 textures into the Material Graph:
   - `_Color` RGB → **Base Color**
   - `_Roughness` R (or RGB) → **Roughness**
   - `_NormalDX` RGB → **Normal**
6. Click **Apply** and **Save**.

### C. Building UI & Menus (UMG Widgets)
1. In `Content/UI/`, right-click → **User Interface → Widget Blueprint** (`WBP_MainMenu`, `WBP_HUD`, `WBP_PauseMenu`).
2. Add a **Canvas Panel** (or Overlay / Vertical Box) from the **Palette** on the left.
3. Add **Text**, **Button**, **Image**, or **Progress Bar** widgets.
4. To wire a button (e.g., `Btn_Play`):
   - Select the Button → in **Details**, rename it `Btn_Play` and scroll down to **Events → `+` On Clicked**.
   - In the Event Graph:
     - Play button: `On Clicked (Btn_Play)` → `Open Level (by Name)` (`L_Main`) or `Remove from Parent` + `Set Input Mode Game Only` + `Set Show Mouse Cursor (False)`.
     - Quit button: `On Clicked (Btn_Quit)` → `Quit Game`.
5. Click **Compile** (top-left) and **Save**!

### D. Adding Audio (`.wav`)
1. Drag `.wav` files into `Content/Audio/SFX/` or `Content/Audio/Music/`.
2. To test in-level: drag a Sound Wave into the viewport (for ambient loops) or right-click → **Create Cue** (`SC_<Name>`) to adjust volume/pitch randomization.
3. For UI button sounds: select a Button in UMG → **Details → Style → Pressed/Hovered Sound**.

---

## 4. How to Report Bugs Clearly to Developer 1

Whenever something breaks, send a 3-line message:
1. **Where:** Level name + Blueprint/Widget name.
2. **Steps:** What you pressed (`Started PIE → pressed E on Door → pressed Esc`).
3. **Result + Log:** Screenshot or copy any red errors from **Window → Output Log**.
