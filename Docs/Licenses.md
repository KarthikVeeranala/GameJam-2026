# Asset Licenses & Attribution Log — Small Beginnings

> **Compliance Summary:** Every third-party asset shipped in **Small Beginnings** (`Win64` Shipping build and public GitHub repository) has been checked for both packaged game distribution and public repository redistribution rules. Required attributions appear here, in `README.md`, and in-game on the **Credits** screen (`WBP_Credits` / `UJamCreditsWidget`).

---

## 1. Soundtrack (CC BY 4.0 — Attribution Required)

| Game Section | Track | Creator | Official Source | License | Exact Credit & Modification Note |
|---|---|---|---|---|---|
| **Main Menu & Opening** | *Moonlight* | Scott Buckley | https://www.scottbuckley.com.au/library/moonlight/ | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `'Moonlight' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au` (48 kHz 16-bit PCM WAV loop) |
| **Chambers 00–02** | *River Flute* | Kevin MacLeod | https://incompetech.com/music/royalty-free/index.php?isrc=USUAN1900005 | **CC BY 4.0** (`http://creativecommons.org/licenses/by/4.0/`) | `"River Flute" Kevin MacLeod (incompetech.com) Licensed under Creative Commons: By Attribution 4.0 License http://creativecommons.org/licenses/by/4.0/` — trimmed from 20:28 to a ~3:30 seamless crossfade loop (`48 kHz` 16-bit WAV) for 4 GB VRAM memory safety |
| **Chambers 03–07** | *Reverie* | Scott Buckley | https://www.scottbuckley.com.au/library/reverie/ | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `'Reverie' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au` (48 kHz 16-bit PCM WAV loop) |
| **Ending & Credits** | *Solace* | Scott Buckley | https://www.scottbuckley.com.au/library/solace/ | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `'Solace' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au` (48 kHz 16-bit PCM WAV) |

---

## 2. 3D Models, Characters & Architectural Ruins

| Asset / Pack | Creator / Source | Official URL | License | Usage in *Small Beginnings* | Attribution Required? |
|---|---|---|---|---|---|
| **RobotExpressive (`SK_CapsuleBot` + 14 animations)** | Tomás Laulhé / Quaternius | https://quaternius.com/ | **CC0 1.0 Universal** | Player automaton mesh & locomotion/idle/emote animations (`/Game/Art/Character/SK_CapsuleBot_Unified/`) | No (credited) |
| **Modular Ruins Pack & Round Columns & Ruins Arch** | Quaternius | https://poly.pizza/m/F2LAK03B0r, https://poly.pizza/m/QwWdOcNIMh, https://poly.pizza/m/n8ZvVFcJhl | **CC0 1.0 Universal** | Outer flanking sanctuary ruins, columns, torches & foliage (`/Game/Art/Environment/BackgroundRuins/`) | No (credited) |
| **Temple of Prophecy: Ruined** | Duncan Anderson | https://poly.pizza/m/7LV6QMkGBNo | **CC BY 4.0** | `NoCollision` outer flanking sanctuary silhouette (`/Game/Art/Environment/BackgroundRuins/TempleOfProphecy/`) | **Yes** |
| **Greek Temple** | Alexandre Thomas (Ashtom) | https://poly.pizza/m/cdMQnl19MB9 | **CC BY 4.0** | `NoCollision` outer flanking temple vista (`/Game/Art/Environment/BackgroundRuins/GreekTemple/`) | **Yes** |
| **Mayan Temple** | Steve Atkins | https://poly.pizza/m/cf3QwX0JqGN | **CC BY 4.0** | Monumental citadel skyline in `L_EndingTerrace` (`/Game/Art/Environment/EndingMonument/`) styled with CC0 limestone materials | **Yes** |
| **Modular Stone Kit & Beveled Puzzle Blocks** | Team Authored | In-repo (`/Game/Art/Environment/Meshes/`, `/Game/Art/PuzzleBlocks/`) | **Project Original** | Procedural/imported limestone slabs, frames, staircases, wall stairwells, beveled `100 cm` block mesh & `X/△/○` emblem decals | — |

---

## 3. Materials, Textures, UI Iconography & Typography

| Resource | Creator / Source | Official URL | License | Usage | Notice |
|---|---|---|---|---|---|
| **Bricks008, Travertine001, Tiles144 (1K PBR sets)** | ambientCG | https://ambientcg.com/ | **CC0 1.0 Universal** | World-aligned matte limestone & ashlar masonry materials (`M_Stone_WorldPBR`, `MI_World_*`) | No attribution required (credited) |
| **Kenney Input Prompts 1.5A (`Double/*_outline.png`)** | Kenney | https://kenney.nl/assets/input-prompts | **CC0 1.0 Universal** | Keyboard & mouse keycap icons (`T_Key_*`) | No attribution required (credited) |
| **Lucide Icons (`book-open`, `compass`, `coins`, `lock`, `pause`, `triangle-alert`, `volume-2`, `rotate-ccw`, `log-out`, `chevron-right`)** | Lucide Icons & Contributors | https://lucide.dev/ (`https://github.com/lucide-icons/lucide`) | **ISC License** | Architectural HUD icons rendered to `64×64` PNGs (`/Game/UI/Assets/Icons/`) | Retain copyright/permission notice |
| **Cormorant Garamond** | Christian Thalmann / Catharsis Fonts | https://github.com/CatharsisFonts/Cormorant | **SIL OFL 1.1** | Display, chapter title & cinematic fonts (`Regular`, `Medium`, `SemiBold`, `Italic`) | Included in Credits & repo; standalone font sale prohibited |
| **Space Grotesk & Inter** | Florian Karsten / Rasmus Andersson (Google Fonts) | https://fonts.google.com/ | **SIL OFL 1.1** | HUD headings, body labels & numeric counters | Included in Credits & repo; standalone font sale prohibited |
| **UI Emblems, Panel Frames, Sanctuary Vista & Laser/VFX** | Team Authored / UE5 Engine Niagara Templates | In-repo (`Content/UI/Assets/`, `Content/Art/Environment/Textures/`, `Content/VFX/`) | **Project Original / UE5 Engine Content** | Group/property badges, `T_Bg_SanctuaryVista` sky/valley horizon, laser & debris VFX | Uses UE5 Engine Niagara templates permitted under Unreal EULA |

---

## 4. Sound Effects & Ambience

| Resource | Creator / Source | Official URL | License | Usage | Notice |
|---|---|---|---|---|---|
| **Interface Sounds, Impact Sounds, Sci-Fi Sounds & RPG Audio (20 WAVs)** | Kenney | https://kenney.nl/assets | **CC0 1.0 Universal** | `SFX_*` cues & pitch/mix variations for laser select/confirm, shatter, grab/release, pressure plates, gates, stairwell traversal, robotic footsteps & chatter | No attribution required (credited) |
| **Chamber Ambient Loop (`A_Ambient_ChamberLoop`)** | Team Curated / Kenney CC0 | In-repo (`Content/Audio/Ambient/`) | **CC0 1.0 Universal** | Continuous 48 kHz stereo chamber ambience loop | Included in Shipping package |
