"""Build 3x2 real-gameplay flipbook demo PNGs from env_rev_v2 captures and import into UE5."""
import sys
from pathlib import Path

SHOT_DIR = Path(r"C:\Users\bhupa\.gemini\antigravity\brain\bffdfd1d-a9f2-4d7f-803f-9606ea7e588d\env_rev_v2")
OUT_PNG_DIR = Path(r"C:\GAMEJAM_2026\Projects\JamStarter_Presentation\Saved\TempImport\TutorialDemos")
CELL_W, CELL_H = 460, 258
COLS, ROWS = 3, 2

DEMOS = {
    "T_Demo_BlueSupport": [
        ("06_hud_L00_blue_only.png", None, "Neutral bridge: walk path blocked"),
        ("07_laser_blue_L00.png", (0.12, 0.14, 0.92, 0.96), "[2] Blue + [Mouse] Aim at X bridge"),
        ("07_laser_blue_L00.png", None, "[LMB] Transform group X -> Blue"),
        ("09_char_idle_right_collision.png", (0.14, 0.16, 0.90, 0.92), "Solid Blue support formed"),
        ("13_char_jump_air.png", (0.14, 0.14, 0.92, 0.92), "[A/D] + [Space] Cross the bridge"),
        ("08_chamber_complete_L00.png", None, "Reach portal to clear chamber"),
    ],
    "T_Demo_RedDestruct": [
        ("15_laser_red_L01.png", (0.10, 0.12, 0.92, 0.92), "[1] Select Red & aim at barrier"),
        ("15_laser_red_L01.png", None, "[LMB] Transform Triangle -> Red"),
        ("16_red_shatter_L01.png", (0.08, 0.12, 0.94, 0.94), "[E] Shatter targeted Red barrier"),
        ("16_red_shatter_L01.png", None, "Barrier breaks permanently"),
        ("17_char_stairwell_L01.png", (0.10, 0.14, 0.92, 0.94), "Advance cleanly through passage"),
        ("17_char_stairwell_L01.png", None, "[W] Climb unlocked wall stairs"),
    ],
    "T_Demo_GreenPushPull": [
        ("19_hud_L02_all_props_preview.png", (0.20, 0.25, 0.95, 0.98), "[3] Select Green & [LMB] confirm"),
        ("20_green_push_L02.png", (0.15, 0.18, 0.92, 0.95), "[E] Stand beside cube & Grab"),
        ("stride_push_12.png", (0.14, 0.16, 0.92, 0.94), "[D] Push Green cube right"),
        ("stride_push_30.png", (0.14, 0.16, 0.92, 0.94), "Slide across floors & stairs"),
        ("21_green_pull_L02.png", (0.15, 0.18, 0.92, 0.95), "[A] Pull cube backward cleanly"),
        ("stride_pull_24.png", (0.14, 0.16, 0.92, 0.94), "[E] Release cube (obeys gravity)"),
    ],
    "T_Demo_PlatesAndGates": [
        ("stride_push_06.png", (0.15, 0.18, 0.92, 0.95), "Move Green cube toward plate"),
        ("23_hud_L04_timed_plate.png", (0.20, 0.22, 0.92, 0.95), "Hold / Timed plates need Green"),
        ("23_hud_L04_timed_plate.png", None, "Active timer & HUD bar count down"),
        ("17_char_stairwell_L01.png", (0.12, 0.14, 0.94, 0.94), "Gate / stairwell opens while powered"),
        ("08_chamber_complete_L00.png", (0.15, 0.15, 0.90, 0.90), "Cross before timed circuit expires"),
        ("T_Thumb_Chamber02.png", None, "Latch plates stay open permanently"),
    ],
    "T_Demo_PropertyLocking": [
        ("24_hud_L07_perm_lock.png", (0.20, 0.18, 0.99, 0.96), "Bordered blocks can lock permanently"),
        ("24_hud_L07_perm_lock.png", None, "Target & transform to Blue / Red / Green"),
        ("07_laser_blue_L00.png", (0.18, 0.18, 0.92, 0.94), "Gold frame seals locked block"),
        ("19_hud_L02_all_props_preview.png", (0.18, 0.22, 0.95, 0.96), "You can still target its linked group"),
        ("15_laser_red_L01.png", (0.12, 0.12, 0.92, 0.92), "Remaining unlocked siblings still change"),
        ("23_hud_L04_timed_plate.png", (0.04, 0.08, 0.92, 0.95), "Plan locked paths before transforming"),
    ],
    "T_Demo_OverviewMode": [
        ("19_hud_L02_all_props_preview.png", None, "Play View: focus near protagonist"),
        ("T_Thumb_Chamber03.png", None, "[Tab] Step back into Overview Mode"),
        ("T_Thumb_Chamber03.png", (0.00, 0.06, 0.72, 0.88), "[Scroll] Pan left & inspect route"),
        ("T_Thumb_Chamber03.png", (0.28, 0.06, 1.00, 0.88), "[Scroll] Pan right toward exit"),
        ("T_Thumb_Chamber03.png", (0.28, 0.20, 0.72, 0.68), "[Ctrl+Scroll] Zoom in on groups"),
        ("T_Thumb_Chamber03.png", None, "[Tab] Return to normal gameplay"),
    ],
}


def generate_all_pngs():
    from PIL import Image, ImageDraw, ImageFont

    def load_crop(filename, crop_box=None):
        path = SHOT_DIR / filename
        if not path.exists():
            raise FileNotFoundError(f"Missing real gameplay shot: {path}")
        img = Image.open(path).convert("RGBA")
        if crop_box:
            w, h = img.size
            img = img.crop((int(crop_box[0] * w), int(crop_box[1] * h), int(crop_box[2] * w), int(crop_box[3] * h)))
        return img.resize((CELL_W, CELL_H), Image.Resampling.LANCZOS)

    def stamp_caption(cell, step_label):
        overlay = Image.new("RGBA", cell.size, (0, 0, 0, 0))
        draw = ImageDraw.Draw(overlay)
        bar_h = 34
        draw.rectangle([0, CELL_H - bar_h, CELL_W, CELL_H], fill=(18, 22, 28, 210))
        draw.rectangle([0, CELL_H - bar_h, CELL_W, CELL_H - bar_h + 2], fill=(214, 178, 106, 220))
        try:
            font = ImageFont.truetype("C:/Windows/Fonts/segoeui.ttf", 15)
        except Exception:
            font = ImageFont.load_default()
        draw.text((14, CELL_H - bar_h + 7), step_label, fill=(244, 240, 230, 255), font=font)
        return Image.alpha_composite(cell, overlay)

    OUT_PNG_DIR.mkdir(parents=True, exist_ok=True)
    for name, frames in DEMOS.items():
        sheet = Image.new("RGBA", (CELL_W * COLS, CELL_H * ROWS), (18, 22, 28, 255))
        for idx, (filename, crop_box, caption) in enumerate(frames[: COLS * ROWS]):
            cell = stamp_caption(load_crop(filename, crop_box), f"{idx + 1}/6  {caption}")
            sheet.paste(cell, ((idx % COLS) * CELL_W, (idx // COLS) * CELL_H))
        sheet.save(OUT_PNG_DIR / f"{name}.png")
        print(f"[DEMOS] Generated sprite sheet {name}.png")


def import_in_unreal():
    import unreal

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    dest = "/Game/UI/Assets/TutorialDemos"
    tasks = []
    for name in DEMOS.keys():
        png = OUT_PNG_DIR / f"{name}.png"
        t = unreal.AssetImportTask()
        t.filename = str(png)
        t.destination_path = dest
        t.destination_name = name
        t.replace_existing = True
        t.automated = True
        t.save = True
        tasks.append(t)

    asset_tools.import_asset_tasks(tasks)
    for name in DEMOS.keys():
        ap = f"{dest}/{name}"
        tex = asset_sub.load_asset(ap)
        if tex:
            tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            tex.set_editor_property("srgb", True)
            asset_sub.save_asset(ap, only_if_is_dirty=False)
            unreal.log(f"[DEMOS] Saved UI texture {ap}")


if __name__ == "__main__":
    if "--generate-only" in sys.argv:
        generate_all_pngs()
    else:
        import_in_unreal()
