"""Assemble actual Unreal capture frames into reviewable environment evidence."""
from pathlib import Path
import argparse
import re
from PIL import Image, ImageDraw


def numbered_frames(folder: Path, prefix: str):
    frames = []
    for path in folder.glob(f"{prefix}_*.png"):
        match = re.fullmatch(rf"{re.escape(prefix)}_(\d+)\.png", path.name)
        if match:
            frames.append((int(match.group(1)), path))
    return [path for _, path in sorted(frames)]


def save_gif(folder: Path, prefix: str, output: str):
    paths = numbered_frames(folder, prefix)
    if len(paths) < 2:
        raise RuntimeError(f"Insufficient {prefix} frames in {folder}")
    images = [Image.open(path).convert("P", palette=Image.Palette.ADAPTIVE, colors=192) for path in paths]
    images[0].save(folder / output, save_all=True, append_images=images[1:], duration=100, loop=0, optimize=True)
    print(f"{output}: {len(images)} frames")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("milestone", type=Path)
    args = parser.parse_args()
    folder = args.milestone.resolve()
    save_gif(folder, "stride_push", "Green_Push.gif")
    save_gif(folder, "stride_pull", "Green_Pull.gif")

    thumbs = [folder / f"T_Thumb_Chamber{i:02d}.png" for i in range(8)]
    if any(not path.is_file() for path in thumbs):
        raise RuntimeError("All eight chamber thumbnails are required")
    sheet = Image.new("RGB", (2560, 800), "#171b20")
    draw = ImageDraw.Draw(sheet)
    for index, path in enumerate(thumbs):
        image = Image.open(path).convert("RGB").resize((640, 360), Image.Resampling.LANCZOS)
        x, y = (index % 4) * 640, (index // 4) * 400
        sheet.paste(image, (x, y + 28))
        draw.text((x + 12, y + 8), f"CHAMBER {index:02d}", fill="#eee4cf")
    sheet.save(folder / "Chamber_Overviews.jpg", quality=92)
    print("Chamber_Overviews.jpg: 8 chambers")


if __name__ == "__main__":
    main()
