"""Runs an example without a visible window, and saves a picture of it.

    python tools/run_example.py core_input_keys
    python tools/run_example.py core_input_keys --frames 90 --screenshot moved.png --input "10 down Right; 60 up Right"
    python tools/run_example.py core_camera_2d --input "30 shot before.png; 31 press Space; 60 shot after.png"
    python tools/run_example.py --all

It saves the last frame, as build/captures/NAME.png if there is no --screenshot. Each frame is 1/60 of a second for the
program. examples/capture.h lists the commands for --input. Instead of a name it also takes the path of a program, for
your own game with capture.h in it.

This does not build anything, so build the example first. --all runs every example that is built, and says which ones failed.
Returns 0 if everything worked. Needs Python 3.8 or newer. On a computer without a screen, run it with xvfb-run -a.
"""

import argparse
import concurrent.futures
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CAPTURES = ROOT / "build" / "captures"
SUFFIX = ".exe" if os.name == "nt" else ""


def example_names():
    """The same names as in premake5.lua."""
    names = {"basic_window", "basic_3d", "model_viewer", "shaders"}
    for category in ("core", "shapes", "textures", "text", "models", "shaders", "audio"):
        for path in (ROOT / "examples" / category).glob("*.c"):
            if path.name != "shaders.c":
                names.add("%s_%s" % (category, path.stem))
    return sorted(names)


def find_program(name, config):
    """The newest one, if it was built for several platforms."""
    path = pathlib.Path(name)
    if path.is_file() and (path.parent != pathlib.Path(".") or path.suffix == ".exe"):
        return path.resolve()
    found = [path for path in ROOT.glob("bin/*/%s/%s%s" % (config, name, SUFFIX))]
    return max(found, key=lambda path: path.stat().st_mtime) if found else None


def make_script(commands, frames, screenshot):
    """Returns the script, and the pictures it will make. Their paths are relative to where the tool was started."""
    lines = []
    pictures = []
    for line in re.split(r"[;\r\n]+", commands):
        line = line.strip()
        shot = re.match(r"(\d+)\s+shot\s+(.+)", line)
        if shot:
            pictures.append(pathlib.Path(shot.group(2)).resolve())
            line = "%s shot %s" % (shot.group(1), pictures[-1])
        if line:
            lines.append(line)
    if screenshot:
        pictures.append(pathlib.Path(screenshot).resolve())
        lines.append("%d shot %s" % (frames, pictures[-1]))
    lines.append("%d quit" % frames)
    return "\n".join(lines), pictures


def run(program, script, pictures, timeout, show=False, arguments=()):
    """Returns what went wrong, or None, and what the program wrote."""
    for picture in pictures:
        if ";" in str(picture):
            return "a path can not have a ; in it: %s" % picture, ""
        picture.parent.mkdir(parents=True, exist_ok=True)
        if picture.is_file():
            picture.unlink()    # An old one would look like success

    environment = dict(os.environ, REYLIB_CAPTURE=script)
    environment.setdefault("SDL_AUDIO_DRIVER", "dummy")
    environment.pop("REYLIB_CAPTURE_SHOW", None)
    if show:
        environment["REYLIB_CAPTURE_SHOW"] = "1"

    try:
        result = subprocess.run([str(program), *arguments], cwd=program.parent, env=environment, timeout=timeout,
                                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    except subprocess.TimeoutExpired as error:
        return ("still running after %g seconds. Was it built with examples/capture.h?" % timeout,
                (error.stdout or b"").decode("utf-8", "replace"))
    except OSError as error:
        return "could not start: %s" % error, ""

    output = result.stdout.decode("utf-8", "replace")
    if result.returncode != 0:
        return "returned %d" % result.returncode, output
    missing = [str(picture) for picture in pictures if not picture.is_file()]
    if missing:
        return "ended without saving " + ", ".join(missing), output
    return None, output


def run_all(options):
    jobs = []
    missing = []
    for name in example_names():
        program = find_program(name, options.config)
        if program:
            script, pictures = make_script("", options.frames, CAPTURES / (name + ".png"))
            jobs.append((name, program, script, pictures))
        else:
            missing.append(name)

    failed = 0
    with concurrent.futures.ThreadPoolExecutor(options.jobs) as pool:
        results = pool.map(lambda job: run(*job[1:], options.timeout), jobs)
        for (name, *_), (problem, output) in zip(jobs, results):
            if problem:
                failed += 1
                print("FAIL %s: %s" % (name, problem))
                print("".join("     %s\n" % line for line in output.splitlines()[-5:]), end="")
    print("%d ran, %d failed, %d are not built. The pictures are in %s" % (len(jobs), failed, len(missing), CAPTURES))
    return 1 if failed or not jobs else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name", nargs="?", help="an example such as core_input_keys, or the path of a program")
    parser.add_argument("arguments", nargs="*", help="passed on to the program")
    parser.add_argument("--all", action="store_true", help="run every example that is built")
    parser.add_argument("--frames", type=int, default=60, help="how many frames to run, 60 if it is not given")
    parser.add_argument("--screenshot", metavar="FILE", help="where to save the last frame: .png, .bmp, .tga or .jpg")
    parser.add_argument("--input", default="", metavar="COMMANDS", help="keys, mouse and more screenshots, see examples/capture.h")
    parser.add_argument("--show", action="store_true", help="show the window")
    parser.add_argument("--config", default="Debug", help="Debug or Release")
    parser.add_argument("--timeout", type=float, default=60, help="in seconds")
    parser.add_argument("--jobs", type=int, default=4, help="how many run at the same time with --all")
    options = parser.parse_args()

    if options.frames < 1:
        parser.error("--frames has to be at least 1")
    if options.all:
        if options.name or options.input or options.screenshot or options.show:
            parser.error("--all does not go together with a name, --input, --screenshot or --show")
        return run_all(options)
    if not options.name:
        parser.error("needs the name of an example, or --all")

    program = find_program(options.name, options.config)
    if not program:
        known = options.name in example_names()
        print("%s is not %s" % (options.name, "built for " + options.config if known else "an example or a program"))
        return 1

    screenshot = options.screenshot or CAPTURES / (program.stem + ".png")
    script, pictures = make_script(options.input, options.frames, screenshot)
    problem, output = run(program, script, pictures, options.timeout, options.show, options.arguments)
    if problem:
        print(output, end="")
        print("%s: %s" % (program.stem, problem))
        return 1
    for picture in pictures:
        print("Saved %s" % picture)
    return 0


if __name__ == "__main__":
    sys.exit(main())
