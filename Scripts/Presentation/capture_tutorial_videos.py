"""Encode continuous live UE gameplay frame sequences into Content/Movies/Tut_*.mp4 via Windows Media Foundation H264."""
import glob
import os
from pathlib import Path
import cv2
import numpy as np

PROJECT_DIR = Path(r"C:\GAMEJAM_2026\Projects\JamStarter_Presentation")
FRAMES_ROOT = PROJECT_DIR / "Saved" / "Milestones" / "TutVideoFrames4"
MOVIES_DIR = PROJECT_DIR / "Content" / "Movies"

CLIPS = [
    ("Tut_BlueSupport", "Blue: Solid Support  |  [2] Select Blue  +  [LMB] Apply"),
    ("Tut_RedDestruct", "Red: Break & Clear  |  [1] Red  +  [E] Shatter / Stomp"),
    ("Tut_GreenPushPull", "Green: Grab, Move & Jump  |  [3] Green  +  [E] Grab  +  [A/D]"),
    ("Tut_PropertyLocking", "Locked Blocks  |  Gold Seal Locks Permanently"),
    ("Tut_PlatesAndGates", "Plates & Gates  |  Weigh Plate With Green Block"),
    ("Tut_OverviewMode", "Chamber Overview  |  [Tab] Overview  +  [Scroll] Pan  +  [Ctrl+Scroll] Zoom"),
]


def encode_clip(clip_name: str, caption: str, src_dir: Path, out_mp4: Path, fps: float = 16.0, size=(768, 432)):
    frames = sorted(glob.glob(str(src_dir / "*.png")))
    if not frames:
        raise RuntimeError(f"No captured frames in {src_dir}")

    MOVIES_DIR.mkdir(parents=True, exist_ok=True)
    if out_mp4.exists():
        out_mp4.unlink()

    fourcc = cv2.VideoWriter_fourcc(*"H264")
    writer = cv2.VideoWriter(str(out_mp4), cv2.CAP_MSMF, fourcc, fps, size)
    if not writer.isOpened():
        writer = cv2.VideoWriter(str(out_mp4), cv2.CAP_FFMPEG, cv2.VideoWriter_fourcc(*"mp4v"), fps, size)
    if not writer.isOpened():
        raise RuntimeError(f"Could not open VideoWriter for {out_mp4}")

    w, h = size
    processed = []
    for fpath in frames:
        img = cv2.imread(fpath)
        if img is None:
            continue
        resized = cv2.resize(img, (w, h), interpolation=cv2.INTER_AREA)
        # Subtle clean bottom caption bar so players immediately understand what action is happening
        overlay = resized.copy()
        cv2.rectangle(overlay, (0, h - 34), (w, h), (16, 20, 26), -1)
        resized = cv2.addWeighted(overlay, 0.72, resized, 0.28, 0)
        cv2.line(resized, (0, h - 34), (w, h - 34), (106, 178, 214), 2)  # BGR antique gold accent
        cv2.putText(resized, caption, (16, h - 11), cv2.FONT_HERSHEY_SIMPLEX, 0.46, (230, 240, 244), 1, cv2.LINE_AA)
        processed.append(resized)

    # Slight hold on first & last frame so the looping demonstration reads clearly
    for _ in range(4):
        writer.write(processed[0])
    for frm in processed:
        writer.write(frm)
    for _ in range(8):
        writer.write(processed[-1])
    writer.release()

    sz = out_mp4.stat().st_size if out_mp4.exists() else 0
    print(f"[VIDEO] Encoded {clip_name}.mp4 from {len(processed)} frames -> {sz} bytes")


def main():
    for clip_name, caption in CLIPS:
        src_dir = FRAMES_ROOT / clip_name
        out_mp4 = MOVIES_DIR / f"{clip_name}.mp4"
        encode_clip(clip_name, caption, src_dir, out_mp4)


if __name__ == "__main__":
    main()
