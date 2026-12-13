"""Run in a normal Windows session with JamStarter_Presentation closed."""
import argparse
import datetime
import os
from pathlib import Path
import re
import shutil
import subprocess
import time

root = Path(__file__).resolve().parents[2]
ue = Path(r"C:\Program Files\Epic Games\UE_5.7\Engine")
project = root / "JamStarter.uproject"
editor = ue / "Binaries/Win64/UnrealEditor-Cmd.exe"
batch = ue / "Build/BatchFiles"
stamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
out = root / "Saved" / "Milestones" / stamp
archive = root.parents[1] / "Builds" / ("Presentation_" + stamp)
env = os.environ.copy()
for key in ["JAM_STAGEF_DIR", "JAM_PRES_SHOT_DIR", "JAM_THUMB_DIR"]:
    env.pop(key, None)


def run(label, args, timeout, extra=None):
    print(label, flush=True)
    with (out / (label + ".txt")).open("wb") as log:
        subprocess.run(args, cwd=root, env={**env, **(extra or {})}, stdout=log,
                       stderr=subprocess.STDOUT, check=True, timeout=timeout)


def suite(label, pattern, minimum, render=False):
    path = out / (label + ".log")
    flags = ["-NullRHI", "-NoSound"]
    extra = {}
    if render:
        flags = ["-game", "-RenderOffScreen", "-ResX=1280", "-ResY=720",
                 "-windowed", "-ForceSound", "-LogCmds=LogTemp Verbose,LogAudio VeryVerbose"]
        extra = {"JAM_STAGEF_DIR": str(out), "JAM_THUMB_DIR": str(out)}
    run(label, [editor, project, "-unattended", "-nop4", "-nosplash", "-NoCrashDialog",
                "-NoLiveCoding", "-abslog=" + str(path), "-UserDir=" + str(out / label),
                "-ExecCmds=Automation RunTests " + pattern + ";Quit", *flags], 900, extra)
    if not path.is_file():
        raise RuntimeError(f"Unreal exited before creating {path}. Run from normal Windows PowerShell.")
    data = path.read_text(encoding="utf-8-sig", errors="replace")
    if render:
        # These capture tests end through FExitGameCommand, which can exit before
        # the controller emits Test Completed. Validate their required PNGs below.
        if "Test Started." not in data or re.search(r"Fatal error|LogAutomationController: Error|Result=\{Failed\}", data):
            raise RuntimeError(f"{label} did not complete cleanly. Inspect {path}")
        print(f"{label} render commands completed; validating captures", flush=True)
        return
    passed = set(re.findall(r"Test Completed. Result=\{Success\}.*?Path=\{(JamStarter\.[^}]+)", data))
    if len(passed) < minimum or re.search(r"Test Completed. Result=\{(?!Success)", data):
        raise RuntimeError(f"{label} passed {len(passed)}. Inspect {path}")
    print(f"{len(passed)} passed", flush=True)


def check_space():
    if shutil.disk_usage(root).free < 35 * 1024**3:
        raise RuntimeError("Insufficient space for package and 25 GiB reserve")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--skip-build", action="store_true", help="Already compiled both targets")
    parser.add_argument("--tests-only", action="store_true")
    parser.add_argument("--render-only", action="store_true")
    args = parser.parse_args()
    if root.name != "JamStarter_Presentation" or not project.exists():
        raise RuntimeError("Run from the presentation worktree")
    check_space()
    out.mkdir(parents=True)
    print(out, flush=True)
    if not args.render_only:
        run("Math", ["python", "Scripts/validate_campaign.py"], 180)
        if not args.skip_build:
            for target, config in [("JamStarterEditor", "Development"), ("JamStarter", "Shipping")]:
                run(config, [batch / "Build.bat", target, "Win64", config, "-Project=" + str(project),
                             "-WaitMutex", "-MaxParallelActions=2", "-NoUBA"], 1800)
        suite("Regression", "JamStarter.", 41)
    # Both capture commands can terminate a game client. Keep sessions independent.
    failures = []
    for label, test in [("Rendered", "StageF_ProductionCampaignShowcase"),
                        ("Overviews", "CaptureProductionThumbnails")]:
        try:
            suite(label, "JamStarter.Presentation." + test, 1, True)
        except Exception as exc:
            failures.append(str(exc))
            print("Render verification incomplete", exc, flush=True)
    for pattern, expected in [("T_Thumb_Chamber*.png", 8), ("stride_push_*.png", 14),
                              ("stride_pull_*.png", 14), ("[0-9][0-9]_*.png", 26)]:
        count = len(list(out.glob(pattern)))
        if count < expected:
            failures.append(f"Missing capture frames {pattern} ({count}/{expected})")
    rendered_log = out / "Rendered.log"
    if rendered_log.is_file():
        log_text = rendered_log.read_text(encoding="utf-8-sig", errors="replace")
        for direction, sign in [("push", 1), ("pull", -1)]:
            samples = [float(value) for value in re.findall(
                rf"JamStride {direction} x=[^ ]+ speed=([-0-9.]+)", log_text)]
            moving = [value for value in samples if value * sign > 80.0]
            if len(moving) < 3:
                failures.append(f"Insufficient moving {direction} samples ({len(moving)}/3)")
    if failures:
        (out / "RenderIncomplete.txt").write_text("\n".join(failures))
        if args.tests_only or args.render_only:
            raise RuntimeError("Review RenderIncomplete.txt in " + str(out))
    if args.tests_only or args.render_only:
        return
    check_space()
    if archive.exists():
        raise FileExistsError(archive)
    run("ShippingPackage", [batch / "RunUAT.bat", "BuildCookRun", "-project=" + str(project),
        "-nop4", "-platform=Win64", "-clientconfig=Shipping", "-build", "-cook", "-stage", "-pak",
        "-iostore", "-archive", "-archivedirectory=" + str(archive), "-unattended",
        "-ubtargs=-MaxParallelActions=2 -NoUBA -WaitMutex"], 3600)
    cooked = root / "Saved/Cooked/Windows/JamStarter/Content"
    needed = ["Maps/L_MainMenu.umap"] + [f"Maps/L_Level0{i}.umap" for i in range(8)]
    for folder in ["Audio", "UI", "Art", "VFX"]:
        needed.extend(str(p.relative_to(root / "Content")) for p in (root / "Content" / folder).rglob("*.uasset"))
    missing = [p for p in needed if not (cooked / p).is_file()]
    (out / "MissingCooked.txt").write_text("\n".join(missing))
    exe = archive / "Windows/JamStarter.exe"
    if not exe.exists() or not list(archive.rglob("*.ucas")) or any(m.endswith(".umap") for m in missing):
        raise RuntimeError("Missing archive, container or production map")
    print("Review unobserved cooked assets", len(missing), flush=True)
    # Leave the packaged game open for the developer's listening and controls check.
    game = subprocess.Popen([str(exe), "-windowed", "-ResX=1280", "-ResY=720",
                             "-UserDir=" + str(out / "Smoke")], cwd=exe.parent)
    time.sleep(20)
    (out / "Launch.txt").write_text(f"{exe}\nBootstrap PID {game.pid} after 20s: {game.poll()}\n")
    print("Package created. Confirm the menu and audio in the game window.", exe, flush=True)


if __name__ == "__main__":
    main()
