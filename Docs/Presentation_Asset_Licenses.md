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
| Remaining 6 Optional Slots (`SFX_PropertyUnlock`, `SFX_PropertyLock`, `SFX_TutorialOpen`, `SFX_TutorialDismiss`, `SFX_Awakening`, `SFX_PlateDeactivate`) *(not yet imported)* | Kenney (`Interface Sounds`, `Sci-Fi Sounds`, `RPG Audio`) *(recommended)* | https://kenney.nl/assets | **CC0 1.0 Universal** *(target)* | `kenney.nl` CDN returned HTTP 403 to non-browser download requests; left unfilled cleanly in `UJamPresentationWorldSubsystem` until manually downloaded via browser or integrated with fallback CC0 cues. |
