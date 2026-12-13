# Presentation Asset Licenses & Attribution Log (Isolated Branch Draft)

> To be reconciled with `Docs/Licenses.md` upon Presentation branch integration. All assets below have been verified on their official distribution pages for **Windows packaged game distribution** and **public GitHub repository redistribution**.

---

## 1. Soundtrack (CC BY 4.0)

| Game Section | Track | Composer | Official Page & Download URL | License & URL | Required Attribution | Modifications / Trimming |
|---|---|---|---|---|---|---|
| **Main Menu & Opening** | **Moonlight** | Scott Buckley | https://www.scottbuckley.com.au/library/moonlight/ | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `'Moonlight' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au` | Converted to 48 kHz 16-bit PCM WAV for UE5 import; looped cleanly. |
| **Chambers 00–02** | **River Flute** | Kevin MacLeod | https://incompetech.com/music/royalty-free/index.php?isrc=USUAN1900005 (`https://incompetech.com/music/royalty-free/mp3-royaltyfree/River%20Flute.mp3`) | **CC BY 4.0** (`http://creativecommons.org/licenses/by/4.0/`) | `"River Flute" Kevin MacLeod (incompetech.com) Licensed under Creative Commons: By Attribution 4.0 License http://creativecommons.org/licenses/by/4.0/` | Trimmed from 20:28 to a ~3:30 seamless crossfade exploration loop (48 kHz 16-bit PCM WAV) to keep build & memory footprint within 4 GB VRAM / 16 GB RAM target. |
| **Chambers 03–07** | **Reverie** | Scott Buckley | https://www.scottbuckley.com.au/library/reverie/ | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `'Reverie' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au` | Converted to 48 kHz 16-bit PCM WAV for UE5 import; looped cleanly. |
| **Ending & Credits** | **Solace** | Scott Buckley | https://www.scottbuckley.com.au/library/solace/ | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `'Solace' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au` | Converted to 48 kHz 16-bit PCM WAV for UE5 import. |

---

## 2. Typography (SIL OFL 1.1)

| Font Family | Faces Imported | Designer / Source | Official URL | License | Attribution / Notice |
|---|---|---|---|---|---|
| **Cormorant Garamond** | `Regular`, `Medium`, `SemiBold`, `Italic` | Christian Thalmann / Catharsis Fonts | https://github.com/CatharsisFonts/Cormorant (`OFL.txt`) & https://fonts.google.com/specimen/Cormorant+Garamond | **SIL Open Font License 1.1** | Include SIL OFL 1.1 notice in Credits & documentation; do not sell standalone font files. |
| **Space Grotesk** *(already in repo)* | `SpaceGrotesk` | Florian Karsten | https://fonts.google.com/ | **SIL Open Font License 1.1** | Included in Credits. |
| **Inter** *(already in repo)* | `Inter` | Rasmus Andersson | https://fonts.google.com/ | **SIL Open Font License 1.1** | Included in Credits. |

---

## 3. SFX Routing & Remaining Unfilled Slots (CC0 1.0)

| Slot / Status | Source Pack / Author | Direct URL | License | Notes |
|---|---|---|---|---|
| 20 Existing Project SFX & Ambience (`SFX_*`, `A_Ambient_ChamberLoop`) *(routed in repo)* | Kenney (`Interface Sounds`, `Sci-Fi Sounds`, `RPG Audio`) & Dev2 | https://kenney.nl/assets | **CC0 1.0 Universal** | Wired to `SC_SFX`, `SC_UI`, and `SC_Ambience` in `Content/Audio/Mix/`. |
| Remaining 6 Optional Slots (`SFX_PropertyUnlock`, `SFX_PropertyLock`, `SFX_TutorialOpen`, `SFX_TutorialDismiss`, `SFX_Awakening`, `SFX_PlateDeactivate`) *(not yet imported)* | Kenney (`Interface Sounds`, `Sci-Fi Sounds`, `RPG Audio`) *(recommended)* | https://kenney.nl/assets | **CC0 1.0 Universal** *(target)* | Left unfilled cleanly in `UJamPresentationWorldSubsystem` until optional additional cues are added. |

---

## 4. UI Iconography, Key Prompts & Stage B Materials (CC0 1.0 / ISC)

| Asset / Pack Name | Category | Creator / Source | Direct URL | License | Notes |
|---|---|---|---|---|---|
| **Kenney Input Prompts 1.5A (`Double/*_outline.png`)** | Keyboard & Mouse Keycaps (`T_Key_1/2/3/W/A/S/D/E/R/Tab/Esc/Space/Scroll/LMB`) | Kenney | https://kenney.nl/assets/input-prompts (`https://github.com/Maaack/Kenney-Input-Prompts`) | **CC0 1.0 Universal** | Outline style imported at `64×64` for HUD & contextual prompts. |
| **Lucide Icons** (`book-open`, `compass`, `coins`, `lock`, `pause`, `triangle-alert`, `volume-2`, `rotate-ccw`, `log-out`, `chevron-right`) | Architectural UI Icons | Lucide Icons & Contributors | https://lucide.dev/ (`https://github.com/lucide-icons/lucide`, `https://github.com/lucide-icons/lucide/blob/main/LICENSE`) | **ISC License** | Rendered crisply in Ivory / Antique Gold at `64×64` PNG and imported to `/Game/UI/Assets/Icons/`. |
| **Original Stage D UI Vector Emblems & Stage B Laser/VFX Materials** | Group Shapes (`X/△/○`), Property Icons, Scrims, Ornaments, `M_CapsuleLaserCore/Halo`, `M_StoneDebris`, `M_ResonancePulse` | Project Presentation Authoring | In-repo (`Content/UI/Assets/Icons/`, `Content/Art/Character/Materials/`) | **Project Original / CC0-compatible** | Procedural vector & Unreal materials with zero third-party restrictions. |
| **Sanctuary Valley Horizon Backdrop & World-Projected Stone Materials** | `T_Bg_SanctuaryVista`, `M_Bg_SanctuaryVista`, `M_Stone_WorldPBR`, `MI_World_Bricks/Tiles/Travertine`, `MI_Ruin_Terracotta/MossStone` | Project Original (`ambientCG` PBR textures + generated skyline vista) | In-repo (`Content/Art/Environment/Textures/`, `Content/Art/Materials/`) | **Project Original / CC0 1.0 Textures** | Stylized ancient sandstone valley horizon backdrop and triplanar world-projected stone materials built from existing CC0 `ambientCG` texture sets. |

### Stage A reuse (2026-12-13)

No additional downloads or new samples. The existing CC0 Kenney effects listed above are reused at runtime. Gate motion uses WallStairwell and Green_Release, the plate uses Green_Grab and Green_Release, block impact uses Land, lock and unlock use Confirm_Blue and Confirm_Green, and tutorials use InteractPrompt and UI_Click. Campaign completion uses a lower RoomClear. The mix changes pitch, level and routing. The original wave data and music are unmodified.

---

## 5. External Background Sanctuary & Monument 3D Assets (Poly Pizza)

| Asset Name | Creator | Official URL | License | Usage |
|---|---|---|---|---|
| **Modular Ruins Pack** (`SM_Bg_ModularRuins`) | Quaternius | https://poly.pizza/m/F2LAK03B0r | **CC0 1.0** | `NoCollision` external ruin structures, trees & torches across `L_Level00..07` (`/Game/Art/Environment/BackgroundRuins/ModularRuins/`). |
| **Temple of Prophecy: Ruined** (`SM_Bg_TempleOfProphecy`) | Duncan Anderson | https://poly.pizza/m/7LV6QMkGBNo | **CC-BY 4.0** | `NoCollision` ruined temple backdrop behind chambers (`/Game/Art/Environment/BackgroundRuins/TempleOfProphecy/`). |
| **Greek Temple** (`SM_Bg_GreekTemple`) | Alexandre Thomas (Ashtom) | https://poly.pizza/m/cdMQnl19MB9 | **CC-BY 4.0** | `NoCollision` distant sanctuary architecture (`/Game/Art/Environment/BackgroundRuins/GreekTemple/`). |
| **Ruins Arch & Round Column** (`SM_Bg_RuinsArch`, `SM_Bg_RoundColumn`) | Quaternius | https://poly.pizza/m/QwWdOcNIMh & https://poly.pizza/m/n8ZvVFcJhl | **CC0 1.0** | `NoCollision` distant columns & arches (`/Game/Art/Environment/BackgroundRuins/`). |
| **Mayan Temple** (`MayanTemple`) | Steve Atkins | https://poly.pizza/m/cf3QwX0JqGN | **CC-BY 4.0** | Monumental citadel skyline on `L_EndingTerrace` (`/Game/Art/Environment/EndingMonument/`). |
