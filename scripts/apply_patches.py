from pathlib import Path
import argparse
import json
import shutil
import subprocess
import tempfile
import os

ROOT = Path(__file__).resolve().parents[1]

parser = argparse.ArgumentParser()
parser.add_argument(
    "--core-dir",
    default=os.environ.get(
        "PLATFORMIO_CORE_DIR",
        str(Path.home() / ".platformio")
    )
)
parser.add_argument(
    "--env",
    default="esp32c6_zigbee_4MB"
)
args = parser.parse_args()

core = Path(args.core_dir).expanduser().resolve()


def apply_patch(package, patch):
    package = package.resolve()
    patch = patch.resolve()

    patch_text = patch.read_text(encoding="utf-8-sig")

    paths = [
        line[6:].strip()
        for line in patch_text.splitlines()
        if line.startswith("+++ b/")
    ]

    with tempfile.TemporaryDirectory() as temp:
        temp = Path(temp)
        local_patch = temp / "change.patch"

        local_patch.write_text(
            patch_text, encoding="utf-8", newline="\n"
        )

        for rel in paths:
            src = package / rel
            dst = temp / rel

            if not src.is_file():
                raise FileNotFoundError(src)

            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_text(
                src.read_text(encoding="utf-8-sig"),
                encoding="utf-8",
                newline="\n"
            )

        def git_apply(*options):
            return subprocess.run(
                ["git", "apply", *options, str(local_patch)],
                cwd=temp,
                capture_output=True,
                text=True
            )

        if git_apply("--reverse", "--check").returncode == 0:
            print(f"ALREADY APPLIED: {patch.name}")
            return

        check = git_apply("--check")

        if check.returncode != 0:
            raise RuntimeError(check.stderr)

        result = git_apply("--whitespace=nowarn")

        if result.returncode != 0:
            raise RuntimeError(result.stderr)

        for rel in paths:
            shutil.copyfile(temp / rel, package / rel)

        print(f"APPLIED: {patch.name}")


framework = core / "packages/framework-arduinoespressif32"

libraries = ROOT / ".pio/libdeps" / args.env

candidates = []

for folder in libraries.glob("NeoPixelBus*"):
    manifest = folder / "library.json"

    if manifest.is_file():
        info = json.loads(
            manifest.read_text(encoding="utf-8-sig")
        )

        if info.get("version") == "2.9.0":
            candidates.append(folder)

if len(candidates) != 1:
    raise RuntimeError(
        f"Expected one NeoPixelBus 2.9.0: {candidates}"
    )

apply_patch(
    candidates[0],
    ROOT / "patches/neopixelbus-2.9.0.patch"
)

apply_patch(
    framework,
    ROOT / "patches/arduino-esp32-3.3.7.patch"
)

apply_patch(framework, ROOT / "patches/zigbee-ota-3.3.7.patch")
print("All dependency patches ready.")
