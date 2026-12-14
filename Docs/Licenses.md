# Asset Licenses & Attribution Log — Small Beginnings (v1.1.0)

> **Compliance Summary:** Every third-party asset shipped in **Small Beginnings** (`Win64` Shipping build and public GitHub repository) has been checked for packaged game distribution and public repository redistribution rules. Required attributions appear here, in `THIRD_PARTY_LICENSES.txt`, in `README.md`, and in-game on the **Credits & Licenses** screen (`WBP_Credits` / `UJamCreditsWidget`).

---

## 1. Soundtrack (CC BY 4.0 — Attribution Required)

| Game Section | Track | Creator | Official Source | License | Exact Credit & Modification Note |
|---|---|---|---|---|---|
| **Main Menu & Opening** | *Moonlight* | Scott Buckley | https://www.scottbuckley.com.au/library/moonlight/ | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `'Moonlight' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au` (48 kHz 16-bit PCM WAV loop; encoded for UE5 shipping) |
| **Chambers 00–02** | *River Flute* | Kevin MacLeod | https://incompetech.com/music/royalty-free/index.php?isrc=USUAN1900005 | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `"River Flute" Kevin MacLeod (incompetech.com) Licensed under Creative Commons: By Attribution 4.0 License http://creativecommons.org/licenses/by/4.0/` — **Modified:** trimmed from 20:28 to a ~3:30 seamless crossfade loop (`48 kHz` 16-bit WAV) for 4 GB VRAM memory safety |
| **Chambers 03–07** | *Reverie* | Scott Buckley | https://www.scottbuckley.com.au/library/reverie/ | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `'Reverie' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au` (48 kHz 16-bit PCM WAV loop) |
| **Ending & Credits** | *Solace* | Scott Buckley | https://www.scottbuckley.com.au/library/solace/ | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `'Solace' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au` (48 kHz 16-bit PCM WAV loop) |

---

## 2. 3D Models, Characters & Architectural Ruins

| Asset / Pack | Creator / Source | Official URL | License | Usage & Modification Notice | Attribution Required? |
|---|---|---|---|---|---|
| **RobotExpressive (`SK_CapsuleBot` + 14 animations)** | Tomás Laulhé / Quaternius | https://quaternius.com/ | **CC0 1.0 Universal** | Player automaton mesh & locomotion/idle/emote animations (`/Game/Art/Character/SK_CapsuleBot_Unified/`); imported & normalized to UE5 capsule bounds | No (credited) |
| **Modular Ruins Pack & Ruins Arch** | Quaternius | https://poly.pizza/m/F2LAK03B0r, https://poly.pizza/m/n8ZvVFcJhl | **CC0 1.0 Universal** | Outer flanking sanctuary ruins, torches & foliage (`/Game/Art/Environment/BackgroundRuins/ModularRuins/`, `RuinsArch/`); unused Round Columns excluded from Shipping cook | No (credited) |
| **Temple of Prophecy: Ruined** | Duncan Anderson | https://poly.pizza/m/7LV6QMkGBNo | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `NoCollision` outer flanking sanctuary silhouette (`/Game/Art/Environment/BackgroundRuins/TempleOfProphecy/`); **Modified:** dark stone material slots replaced with CC0 ambientCG limestone materials and staged at non-colliding background depth | **Yes** |
| **Greek Temple** | Alexandre Thomas (Ashtom) | https://poly.pizza/m/cdMQnl19MB9 | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | `NoCollision` outer flanking temple vista (`/Game/Art/Environment/BackgroundRuins/GreekTemple/`); **Modified:** dark stone material slots replaced with CC0 ambientCG limestone materials and staged at non-colliding background depth | **Yes** |
| **Mayan Temple** | Steve Atkins | https://poly.pizza/m/cf3QwX0JqGN | **CC BY 4.0** (`https://creativecommons.org/licenses/by/4.0/`) | Monumental citadel skyline in `L_EndingTerrace` (`/Game/Art/Environment/EndingMonument/MayanTemple`); **Modified:** stone material slots styled with CC0 limestone PBR instances (`MI_Stone_LimestoneTrim`, `MI_Stone_AshlarWall`, `MI_Stone_FloorSlab`) and converted `NoCollision` sky vista | **Yes** |
| **Modular Stone Kit, Carved Stone Rune Blocks & UI Kit** | Solo Developer Authored (Karthik Veeranala) | In-repo (`/Game/Art/Environment/Meshes/`, `/Game/Art/PuzzleBlocks/`) | **Project Original** | Procedural/imported limestone slabs, frames, staircases, wall stairwells, beveled/sculpted `100 cm` carved stone rune blocks (`SM_CarvedStoneBlock_100` + `M_CarvedPuzzleBlock_Master` + `X/△/○` rune masks), and in-engine rendered Windows icon/promo captures | — |

---

## 3. Materials, Textures, UI Iconography, Typography & Generative AI Asset

| Resource | Creator / Source | Official URL | License / Provenance | Usage & Notice |
|---|---|---|---|---|
| **Bricks008, Travertine001, Tiles144 (1K PBR sets)** | ambientCG | https://ambientcg.com/ | **CC0 1.0 Universal** | World-aligned matte limestone & ashlar masonry materials (`M_Stone_Master`, `MI_World_*`) |
| **Kenney Input Prompts 1.5A (`Double/*_outline.png`)** | Kenney | https://kenney.nl/assets/input-prompts | **CC0 1.0 Universal** | Keyboard & mouse keycap icons (`T_Key_*`) |
| **Lucide Icons (`book-open`, `compass`, `coins`, `lock`, `pause`, `triangle-alert`, `volume-2`, `rotate-ccw`, `log-out`, `chevron-right`)** | Lucide Icons & Contributors | https://lucide.dev/ (`https://github.com/lucide-icons/lucide`) | **ISC License** | Architectural HUD icons rendered to `64×64` PNGs (`/Game/UI/Assets/Icons/`); ISC copyright & permission notice preserved below |
| **Cormorant Garamond** | Christian Thalmann / Catharsis Fonts | https://github.com/CatharsisFonts/Cormorant | **SIL OFL 1.1** | Display, chapter title & cinematic fonts (`Regular`, `Medium`, `SemiBold`, `Italic`); full SIL OFL 1.1 text preserved below |
| **Space Grotesk & Inter** | Florian Karsten / Rasmus Andersson (Google Fonts) | https://fonts.google.com/ | **SIL OFL 1.1** | HUD headings, body labels & numeric counters; full SIL OFL 1.1 text preserved below |
| **Tutorial Captures, Emblems, UI Frames & Laser/VFX** | Project Original / UE5 Engine Niagara Templates | In-repo (`Content/UI/`, `Content/VFX/`) | **Project Original / Unreal Engine EULA** | Programmatically rendered group/property badges, panel 9-slice textures, real-time chamber tutorial MP4 recordings, and UE5 Niagara template-derived VFX |
| **Sanctuary Sky & Valley Vista (`T_Bg_SanctuaryVista`)** | Generated via Antigravity `image-generator` (Nano Banana) | In-repo (`Content/Art/Environment/Textures/T_Bg_SanctuaryVista`) | **AI-Generated Texture (Disclosed)** | Painted distant horizon backdrop texture used in `M_Bg_SanctuaryVista`; explicitly disclosed in [`Docs/AI_Assistance.md`](AI_Assistance.md), `THIRD_PARTY_LICENSES.txt`, and Credits |

---

## 4. Sound Effects & Ambience

| Resource | Creator / Source | Official URL | License | Usage |
|---|---|---|---|---|
| **Interface Sounds, Impact Sounds, Sci-Fi Sounds & RPG Audio (20 WAVs)** | Kenney | https://kenney.nl/assets | **CC0 1.0 Universal** | `SFX_*` cues & pitch/mix variations for laser select/confirm, shatter, grab/release, pressure plates, gates, stairwell traversal, robotic footsteps & chatter |
| **Chamber Ambient Loop (`A_Ambient_ChamberLoop`)** | Team Curated / Kenney CC0 | In-repo (`Content/Audio/Ambient/`) | **CC0 1.0 Universal** | Continuous 48 kHz stereo chamber ambience loop |

---

## 5. Full License Texts (Included in Packaged Builds via `THIRD_PARTY_LICENSES.txt`)

### ISC License (Lucide Icons)

```text
Copyright (c) for portions of Lucide are held by Cole Bemis 2013-2022 as part of Feather (MIT).
All other copyright (c) for Lucide are held by Lucide Contributors 2022.

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
```

### SIL Open Font License Version 1.1 (`Cormorant Garamond`, `Space Grotesk`, `Inter`)

```text
SIL OPEN FONT LICENSE Version 1.1 - 26 February 2007

PREAMBLE
The goals of the Open Font License (OFL) are to stimulate worldwide
development of collaborative font projects, to support the font creation
efforts of academic and linguistic communities, and to provide a free and
open framework in which fonts may be shared and improved in partnership
with others.

The OFL allows the licensed fonts to be used, studied, modified and
redistributed freely as long as they are not sold by themselves. The
fonts, including any derivative works, can be bundled, embedded,
redistributed and/or sold with any software provided that any reserved
names are not used by derivative works. The fonts and derivatives,
however, cannot be released under any other type of license. The
requirement for fonts to remain under this license does not apply
to any document created using the fonts or their derivatives.

DEFINITIONS
"Font Software" refers to the set of files released by the Copyright
Holder(s) under this license and clearly marked as such. This may
include source files, build scripts and documentation.

"Reserved Font Name" refers to any names specified as such after the
copyright statement(s).

"Original Version" refers to the collection of Font Software components as
distributed by the Copyright Holder(s).

"Modified Version" refers to any derivative made by adding to, deleting,
or substituting -- in part or in whole -- any of the components of the
Original Version, by changing formats or by porting the Font Software to a
new environment.

"Author" refers to any designer, engineer, programmer, technical
writer or other person who contributed to the Font Software.

PERMISSION & CONDITIONS
Permission is hereby granted, free of charge, to any person obtaining
a copy of the Font Software, to use, study, copy, merge, embed, modify,
redistribute, and sell modified and unmodified copies of the Font
Software, subject to the following conditions:

1) Neither the Font Software nor any of its individual components,
in Original or Modified Versions, may be sold by itself.

2) Original or Modified Versions of the Font Software may be bundled,
redistributed and/or sold with any software, provided that each copy
contains the above copyright notice and this license. These can be
included either as stand-alone text files, human-readable headers or
in the appropriate machine-readable metadata fields within text or
binary files as long as those fields can be easily viewed by the user.

3) No Modified Version of the Font Software may use the Reserved Font
Name(s) unless explicit written permission is granted by the corresponding
Copyright Holder. This restriction only applies to the primary font name as
presented to the users.

4) The name(s) of the Copyright Holder(s) or the Author(s) of the Font
Software shall not be used to promote, endorse or advertise any
Modified Version, except to acknowledge the contribution(s) of the
Copyright Holder(s) and the Author(s) or with their explicit written
permission.

5) The Font Software, modified or unmodified, in part or in whole,
must be distributed entirely under this license, and must not be
distributed under any other license. The requirement for fonts to
remain under this license does not apply to any document created
using the fonts.

TERMINATION
This license becomes null and void if any of the above conditions are
not met.

DISCLAIMER
THE FONT SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO ANY WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT
OF COPYRIGHT, PATENT, TRADEMARK, OR OTHER RIGHT. IN NO EVENT SHALL THE
COPYRIGHT HOLDER BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
INCLUDING ANY ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF
OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR PERFORMANCE OF THE
FONT SOFTWARE.
```
