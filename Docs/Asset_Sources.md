# Curated Asset, Audio & VFX Resource List (UE 5.7.4)

> **Rule:** Never assume "free download" means "free for commercial use" or "no attribution." Always log every asset used in `Docs/Licenses.md` before final packaging.  
> **Memory Note:** Target **1K–2K textures** wherever possible to stay within a **4 GB VRAM / 16 GB RAM** budget, and keep large raw asset packs outside the Git repository.

---

## A. 3D Environments & Architecture

| Resource | Direct URL | Best For | Formats | UE 5.7 Compatibility | License / Attribution | Approx. Size |
|---|---|---|---|---|---|---|
| **Quixel Megascans (via Fab)** | https://www.fab.com/ | Photorealistic rocks, terrain surfaces, foliage, ruins, indoor/outdoor props | `.uasset` (Fab plugin / download), FBX, textures | Native UE 5.7 (Nanite & PBR) | **Fab Standard License** — free for personal & commercial games; no standalone asset redistribution | Selective per-asset (10–200 MB/asset at 2K) |
| **KitBash3D — Cargo (`Mission to Minerva`)** *(Postponed for low-VRAM workflows)* | https://kitbash3d.com/pages/cargo | Sci-fi settlements, habitats, rovers, modular futuristic structures | UE5 `.uasset` via Cargo | High VRAM/RAM/disk requirements (`8 GB VRAM` / `32 GB RAM` recommended) | **KitBash3D Free Kit / Individual Tier** | Heavy (**2K–15 GB**; avoid on 4 GB VRAM laptops) |
| **Kenney — City Kit (Commercial) & Nature Kit & Furniture Kit** | https://kenney.nl/assets | Clean stylized/low-poly modular buildings, roads, trees, rocks, indoor furniture | `.fbx`, `.glb`, `.obj`, `.png` | Direct FBX/GLTF import; set uniform scale on import | **CC0 1.0 (Public Domain)** — commercial OK, no attribution required | Very light (**5–40 MB** per kit) |
| **Poly Haven — 3D Models & HDRIs** | https://polyhaven.com/ | Hero props, vegetation, interior decor, 16-bit/32-bit SkyLight HDRIs | `.fbx`, `.gltf`, `.exr`, `.hdr`, `.png` | Direct FBX + EXR/HDR SkyLight import (use 1K–2K textures) | **CC0 1.0 (Public Domain)** — commercial OK, no attribution required | Light–Medium (**10–150 MB** per asset at 2K) |
| **itch.io PSX & Modular Low-Poly Kits (e.g., valsekamerplant, Quaternius, KayKit)** | https://itch.io/game-assets/tag-cc0 | Stylized/retro modular walls, vents, dungeons, horror/PSX interiors | `.fbx`, `.glb`, `.obj`, `.png` | Direct FBX/GLTF import | **Varies per creator** — filter by `tag-cc0` or verify page license (`CC0` vs `CC BY`) | Very light (**5–80 MB** per pack) |

---

## B. Characters & Animations

| Resource | Direct URL | Best For | Formats | UE 5.7 Compatibility | License / Attribution | Approx. Size |
|---|---|---|---|---|---|---|
| **Adobe Mixamo** | https://www.mixamo.com/ | Humanoid characters + idle, walk, run, jump, combat, hit-reaction animations | `.fbx` (select `FBX Binary`, 30/60 fps) | Good — import skeletal mesh & retarget to UE5 Manny/Quinn via **IK Rig & IK Retargeter** | **Mixamo Terms** — free for personal & commercial games; **no attribution required**; no standalone raw FBX redistribution or ML training | **1–15 MB** per character/clip |
| **Quaternius — Universal Base Characters & Universal Animation Library (1 & 2)** | https://quaternius.com/ | Modular low-poly characters + 120–130+ locomotion, combat, parkour, emote animations | `.fbx`, `.glb` (includes UE-ready retargeting exports) | High — explicitly includes UE retargeting-friendly exports | **CC0 1.0 (Public Domain)** — commercial OK, no attribution required | Light (**10–60 MB**) |
| **KayKit — Character Packs & Character Animations (Kay Lousberg)** | https://kaylousberg.itch.io/ | Stylized adventurers, skeletons, mystery characters + 130+ combat/movement animations | `.fbx`, `.gltf` | Direct FBX import + UE IK Retargeter | **CC0 1.0 (Public Domain)** — commercial OK, no attribution required | Light (**15–80 MB**) |
| **Fab — Game Animation Sample Project (Epic Games)** | https://www.fab.com/ | Realistic AAA locomotion & Motion Matching animations (use selectively if needed) | UE Project / `.uasset` | Native UE 5.x (verify 5.7 project conversion before merging) | **Fab Standard License** (Epic sample content) | **Large (several GB)** — download only if building a realistic 3D third-person game |

---

## C. Sound Effects & Music

| Resource | Direct URL | Best For | Formats | UE 5.7 Compatibility | License / Attribution | Approx. Size |
|---|---|---|---|---|---|---|
| **Sonniss `#GameAudioGDC` Archive** | https://sonniss.com/gameaudiogdc | AAA footsteps, impacts, ambient beds, doors, sci-fi, horror foley | `.wav` (16/24-bit, 44.1/48 kHz) | Native `.wav` import (UE prefers 16-bit 48 kHz PCM `.wav`) | **Sonniss GDC Royalty-Free License** — commercial OK, unlimited projects, **no attribution required**, no raw resale, no AI/ML training | **Large (multi-GB bundles)** — browse or pull specific folders only |
| **Kenney — Audio Packs (`Interface Sounds`, `Impact Sounds`, `Sci-Fi Sounds`, `RPG Audio`)** | https://kenney.nl/assets | Crisp UI clicks/hovers, footsteps, hits, doors, retro sci-fi lasers/beeps | `.ogg`, `.wav` | Direct `.wav` import (convert `.ogg` to `.wav` in Audacity if needed) | **CC0 1.0 (Public Domain)** — commercial OK, no attribution required | Very light (**2–25 MB** per pack) |
| **Freesound (Filtered to CC0)** | https://freesound.org/ | Targeted horror drones, footsteps, creature sounds, ambient wind/room tone, interaction foley | `.wav`, `.flac`, `.mp3`, `.ogg` | Convert to 16-bit 48 kHz `.wav` in Audacity before importing into UE | **Mixed licenses!** Filter sidebar by **CC0** only; if using **CC BY**, record exact author + sound URL in `Docs/Licenses.md` | **0.5–20 MB** per clip |
| **itch.io CC0 / Lo-Fi Horror & Utility SFX** | https://itch.io/game-assets/tag-cc0 | Horror stingers, ambience, retro UI blips | `.wav`, `.ogg`, `.mp3` | Convert to `.wav` in Audacity | **Verify per asset page** (`CC0` vs `CC BY`) | Very light (**5–50 MB**) |

---

## D. Materials, Textures, UI & VFX

| Resource | Direct URL | Best For | Formats | UE 5.7 Compatibility | License / Attribution | Approx. Size |
|---|---|---|---|---|---|---|
| **ambientCG** | https://ambientcg.com/ | Seamless PBR terrain, concrete, metal, wood, fabric, sci-fi panels | `.zip` with PNG/JPG (`_Color`, `_NormalDX`, `_Roughness`, `_AmbientOcclusion`) | Native UE PBR — always pick **`_NormalDX`** (DirectX) at **1K or 2K** | **CC0 1.0 (Public Domain)** — commercial OK, no attribution required | **5–40 MB** per 2K material ZIP |
| **Poly Haven — PBR Textures** | https://polyhaven.com/textures | High-detail seamless ground, brick, wood, rock textures | `.png` / `.jpg` / `.exr` | Import at **1K–2K** for 4 GB VRAM safety | **CC0 1.0 (Public Domain)** | **10–60 MB** per 2K texture set |
| **Kenney — UI Pack & Game Icons** | https://kenney.nl/assets | Buttons, panels, health bars, sliders, crosshairs, prompts | `.png`, `.svg` | Direct `.png` import into UMG Widgets (set Texture Group to `UI`) | **CC0 1.0 (Public Domain)** | Very light (**2–20 MB**) |
| **Game-icons.net** | https://game-icons.net/ | 4,000+ crisp vector/PNG icons (weapons, skills, inventory, status, keys) | `.svg`, `.png` | Direct `.png` import into UMG | **CC BY 3.0** — **Attribution REQUIRED** in credits / `Docs/Licenses.md` | Tiny (**< 1 MB** per icon batch) |
| **Google Fonts (`Inter`, `Orbitron`, `Space Grotesk`)** | https://fonts.google.com/ | Clean HUD readability (`Inter`), sci-fi headers (`Orbitron`), stylized UI (`Space Grotesk`) | `.ttf`, `.otf` | Direct `.ttf`/`.otf` import creates UE Font Face asset | **SIL Open Font License (OFL 1.1)** — commercial OK inside packaged games | Tiny (**< 5 MB** per family) |
| **Fab — Niagara Examples Pack (Epic Games)** | https://www.fab.com/listings/0e188eca-4e54-4fb2-a9ed-d8b8a565e600 | 50+ ready-made real-time Niagara VFX (fire, smoke, sparks, explosions, impacts) | `.uasset` (Niagara Systems) | Native UE 5.x Niagara (migrate only needed systems to keep build small) | **Fab Standard License** — free for UE projects | Medium (**~300–800 MB** pack) |

---

## E. Quick Genre Shortlists (Download Only After Theme Announcement)

- **Horror / Psychological Survival:** Freesound CC0 room tones + creaks, ambientCG 2K concrete/wood/plaster (`_NormalDX`), Mixamo/Quaternius characters, `Inter` font.
- **Sci-Fi / Space / Action:** Kenney `Sci-Fi Sounds` + `Interface Sounds`, `Orbitron` font, Epic `Niagara Examples Pack` sparks/impacts, selective Fab/ambientCG 2K panels.
- **Stylized / Arcade / Puzzle / Platformer:** Kenney `Nature/City/Furniture/UI` kits, Quaternius or KayKit characters + animations, Kenney `Impact Sounds`, `Space Grotesk` font.

---

## F. Jam Imported Assets Inventory (`dev2/asset-gathering`)

- **UI Assets (`/Game/UI/Assets/`):**
  - `Fonts/`: `SpaceGrotesk`, `Inter` (Google Fonts, SIL OFL 1.1)
  - `Icons/`: 14 white-on-transparent `256×256` PNGs (`T_Icon_Group_X/Triangle/Circle`, `T_Icon_Prop_Neutral/Red/Blue/Green`, `T_Icon_HUD_Points/Lock/Pause/Retry/Exit/Hazard/Audio`) + `T_UI_PanelFrame_9Slice` (CC0 1.0)
  - `KeyPrompts/`: 14 curated PNGs from Kenney `Input Prompts` (`T_Key_A/D/W/S/Space/1/2/3/E/R/Tab/Esc/LMB/Scroll`, CC0 1.0)
- **Environment & Materials (`/Game/Art/Environment/` & `/Game/Art/Materials/`):**
  - `Textures/`: 1K `_Color`, `_NormalDX`, `_Roughness`, `_AmbientOcclusion` from ambientCG `Bricks008`, `Travertine001`, `Tiles144` (CC0 1.0)
  - `Materials/`: `M_Stone_Master` (world-space box-projected PBR), `MI_Stone_AshlarWall`, `MI_Stone_LimestoneTrim`, `MI_Stone_FloorSlab`, `MI_Stone_StairTread`, `MI_Stone_DoorPanel`
  - `Meshes/`: `SM_Arch_FloorSlab`, `SM_Arch_WallPanel`, `SM_Arch_Pillar`, `SM_Arch_Balustrade`, `SM_Arch_Doorframe`, `SM_Arch_DoorPanel`, `SM_Arch_Archway`, `SM_Arch_RecessFrame`, `SM_Arch_Staircase_400x200`, `SM_Arch_Staircase_Half_200x100`
- **Puzzle Blocks (`/Game/Art/PuzzleBlocks/`):**
  - `Meshes/SM_PuzzleBlock_Beveled` (`100×100×100 cm` centered-pivot beveled cube)
  - `M_PuzzleBlock_Styled` (`Color`, `HighlightColor`, `HighlightStrength` compatible with `M_PuzzleBlock_Base`) + `MI_Block_Preview_Red/Blue/Green`
  - `Textures/T_Emblem_X/Triangle/Circle` + `M_Emblem_Decal` + `MI_Emblem_X/Triangle/Circle` (separate from cube UVs)
- **Character (`/Game/Art/Character/SK_CapsuleBot_Unified/`):**
  - `SkeletalMeshes/SK_CapsuleBot` + `SK_CapsuleBot_Skeleton` + 14 animation sequences (`Idle`, `Walking`, `Running`, `Jump`, `WalkJump`, `Punch`, `Death`, etc., CC0 1.0)
- **Audio (`/Game/Audio/`):**
  - `SFX/`: 20 curated 16-bit 48 kHz `.wav` clips from Kenney `Interface Sounds`, `Impact Sounds`, `Sci-Fi Sounds` (CC0 1.0)
  - `Ambient/`: `A_Ambient_ChamberLoop` (looping 48 kHz `.wav`, CC0 1.0)
- **VFX (`/Game/VFX/`):**
  - `NS_BeamSpark`, `NS_PropertyPulse`, `NS_RedShatter`, `NS_ExitShimmer` (UE5 Engine Niagara Lightweight Templates)
- **Ending Monument (`/Game/Art/Environment/EndingMonument/`):**
  - `MayanTemple`: Combined stepped pyramid sanctuary (`https://poly.pizza/m/cf3QwX0JqGN`, *Mayan Temple* by Steve Atkins, Creative Commons Attribution / CC-BY, styled with `MI_Stone_LimestoneTrim`, `MI_Stone_AshlarWall`, and `MI_Stone_FloorSlab` in `L_EndingTerrace`)
