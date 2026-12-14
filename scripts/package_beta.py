"""Package the ESP32-C6 beta from build outputs only. Requires esptool 5.x."""
import argparse
import csv
import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / ".pio/build/esp32c6_zigbee_4MB"
VERSION = "0.7.0-beta"
PREFIX = f"WLED-Zigbee-Native-v{VERSION}"
FLASH_SIZE = 0x400000


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify_image(data, name):
    require(len(data) > 56 and data[0] == 0xE9, f"{name}: invalid image header")
    require(struct.unpack_from("<H", data, 12)[0] == 13, f"{name}: expected ESP32-C6")
    require(data[23] == 1 and hashlib.sha256(data[:-32]).digest() == data[-32:],
            f"{name}: bad or missing image digest")


def verify_partitions(data):
    with (ROOT / "partitions_wled_zigbee_4mb.csv").open(encoding="utf-8-sig") as src:
        expected = [(r[0].strip(), int(r[3], 0), int(r[4], 0)) for r in csv.reader(src)
                    if r and not r[0].startswith("#")]
    actual = []
    for pos in range(0, len(data), 32):
        entry = data[pos:pos + 32]
        if entry[:2] != b"\xaa\x50":
            break
        offset, size, label = struct.unpack_from("<II16s", entry, 4)
        actual.append((label.rstrip(b"\0").decode(), offset, size))
    require(actual == expected and ("app0", 0x10000, 0x300000) in actual,
            "Unexpected partition layout")


def stage(out, core):
    app = BUILD / "firmware.bin"
    boot = BUILD / "bootloader.bin"
    table = BUILD / "partitions.bin"
    ota = core / "packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
    firmware = app.read_bytes()
    verify_image(firmware, "application")
    verify_image(boot.read_bytes(), "bootloader")
    verify_partitions(table.read_bytes())
    require(len(firmware) <= 0x300000, "Application exceeds app0")
    require(VERSION.encode() in firmware and b"WLED_ALIVE:" in firmware, "Wrong build")
    require(b"const fxNames = " not in firmware and b"const paletteNames = " not in firmware,
            "Disable WLED_ZB_DUMP_CATALOG for the release")
    require(ota.stat().st_size == 0x2000, "Invalid boot_app0 size")
    factory = out / f"{PREFIX}-factory.bin"
    subprocess.run([sys.executable, "-m", "esptool", "--chip", "esp32c6", "merge-bin",
                    "-o", str(factory), "--flash-size", "4MB", "--pad-to-size", "4MB",
                    "0x0", str(boot), "0x8000", str(table), "0xe000", str(ota),
                    "0x10000", str(app)], check=True)
    data = factory.read_bytes()
    require(len(data) == FLASH_SIZE, "Incorrect factory size")
    verify_image(data[:boot.stat().st_size], "merged bootloader")
    end = boot.stat().st_size
    for start, path in [(0x8000, table), (0xe000, ota), (0x10000, app)]:
        raw = path.read_bytes()
        require(start >= end and data[end:start] == b"\xff" * (start - end), "Invalid padding")
        require(data[start:start + len(raw)] == raw, f"Bad merge at {start:#x}")
        end = start + len(raw)
    require(data[end:] == b"\xff" * (FLASH_SIZE - end), "Unexpected data after app")
    (out / f"{PREFIX}-firmware.bin").write_bytes(firmware)
    for path in ["LICENSE", "docs/FLASHING.md", f"docs/RELEASE-v{VERSION}.md",
                 "zigbee2mqtt/wled-zb-c6.mjs", "zigbee2mqtt/WLED-ZB-C6.png"]:
        shutil.copyfile(ROOT / path, out / Path(path).name)
    sums = "".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n"
                   for p in sorted(out.iterdir(), key=lambda p: p.name.lower()))
    (out / "SHA256SUMS.txt").write_text(sums, encoding="ascii", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core-dir", type=Path,
                        default=os.environ.get("PLATFORMIO_CORE_DIR", str(Path.home() / ".platformio")))
    parser.add_argument("--out", type=Path, default=ROOT / "build_output" / PREFIX)
    args = parser.parse_args()
    out = args.out.resolve()
    if out.exists():
        parser.error(f"Choose a new --out directory, already exists: {out}")
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as tmp:
        folder = Path(tmp) / "assets"
        folder.mkdir()
        stage(folder, args.core_dir.expanduser().resolve())
        folder.rename(out)
    print(f"Verified package: {out}")


if __name__ == "__main__":
    main()
