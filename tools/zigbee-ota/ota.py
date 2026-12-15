"""Private WLED-ZB-C6 OTA kit. Preparation is offline. Only 'install' touches serial."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import time
from cryptography.hazmat.primitives import hashes, serialization as ser
from cryptography.hazmat.primitives.asymmetric import ec, utils

ROOT = Path(__file__).resolve().parent
PRIVATE = Path.home() / ".wled-zb-c6"
VENDOR, IMAGE, SLOT = 0xfff1, 0xc604, 0x1e0000
MAGIC = 0x0beef11e
HEADER = struct.Struct("<IHHHHHIH32sI")
META = struct.Struct("<4sHHII32s")
SIGN = ec.ECDSA(hashes.SHA256())


def check(ok, text):
    if not ok:
        raise ValueError(text)


def read_app(data):
    check(256 <= len(data) <= SLOT and data[0] == 0xe9 and data[12:14] == b"\x0d\x00",
          "Expected ESP32-C6 A/B application, not a factory image")
    check(data[23] == 1 and hashlib.sha256(data[:-32]).digest() == data[-32:], "Bad ESP image hash")
    versions = re.findall(rb"WLED-C6-AB1:0\.8\.0-a(\d+) slot=", data)
    check(len(versions) == 1 and 0 < int(versions[0]) < 256, "Wrong firmware family or build")
    return 0x80000 + int(versions[0])


def public_bytes(key):
    return key.public_key().public_bytes(ser.Encoding.X962, ser.PublicFormat.UncompressedPoint)


def load_key(create=False):
    keyfile = PRIVATE / "signing-key.pem"
    if create and not keyfile.exists():
        PRIVATE.mkdir(mode=0o700, parents=True, exist_ok=True)
        key = ec.generate_private_key(ec.SECP256R1())
        with os.fdopen(os.open(keyfile, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600), 'wb') as f:
            f.write(key.private_bytes(ser.Encoding.PEM, ser.PrivateFormat.PKCS8, ser.NoEncryption()))
        print("Created private key. Back it up securely and never share it:", keyfile)
    key = ser.load_pem_private_key(keyfile.read_bytes(), password=None)
    check(isinstance(key, ec.EllipticCurvePrivateKey) and key.curve.name == "secp256r1", "Wrong key")
    return key


def pack(app, key):
    version = read_app(app)
    manifest = META.pack(b"WZB1", VENDOR, IMAGE, version, len(app), app[-32:])
    r, s = utils.decode_dss_signature(key.sign(manifest, SIGN))
    body = manifest + r.to_bytes(32, "big") + s.to_bytes(32, "big") + app
    size = HEADER.size + 6 + len(body)
    return (HEADER.pack(MAGIC, 0x100, HEADER.size, 0, VENDOR, IMAGE, version, 2,
                        b"WLED-ZB-C6 AB1", size) + struct.pack("<HI", 0, len(body)) + body)


def verify(blob, public):
    magic, hv, hl, fc, vendor, image, version, stack, _, size = HEADER.unpack_from(blob)
    check((magic, hv, hl, fc, vendor, image, stack, size) ==
          (MAGIC, 0x100, 56, 0, VENDOR, IMAGE, 2, len(blob)), "Unexpected OTA header")
    check(struct.unpack_from("<HI", blob, hl) == (0, len(blob)-62), "Invalid element")
    manifest = blob[62:110]
    app = blob[174:]
    check(version == read_app(app), "Inconsistent build")
    check(manifest == META.pack(b"WZB1", VENDOR, IMAGE, version, len(app), app[-32:]), "Wrong manifest")
    signature = utils.encode_dss_signature(int.from_bytes(blob[110:142], "big"),
                                           int.from_bytes(blob[142:174], "big"))
    public.verify(signature, manifest, SIGN)
    return version


def publish_locally(app, key):
    blob = pack(app, key)
    version = verify(blob, key.public_key())
    out = ROOT / "z2m"
    out.mkdir(exist_ok=True)
    name = f"wled-c6-{version:08x}.ota"
    image = out / name
    image.write_bytes(blob)
    verify(image.read_bytes(), key.public_key())
    entry = dict(fileName=name, url=name, manufacturerCode=VENDOR, imageType=IMAGE,
                 fileVersion=version, fileSize=len(blob), modelId="WLED-ZB-C6",
                 manufacturerName=["Medjai"], sha512=hashlib.sha512(blob).hexdigest())
    (out / "wled-index.json").write_text(json.dumps([entry], indent=2)+"\n", encoding="utf-8")
    print("Signed and verified. Copy this image and wled-index.json to the Z2M data directory:", image)


def check_kit():
    sums = json.loads((ROOT / "kit.json").read_text(encoding="utf-8"))
    for name in ("app-a1.bin", "app-a3.bin", "partitions.bin", "boot_app0.bin", "wled-zb-c6.mjs"):
        check(hashlib.sha256((ROOT / name).read_bytes()).hexdigest() == sums[name], "Damaged file: " + name)
    check(read_app((ROOT / "app-a1.bin").read_bytes()) == 0x80001, "Incorrect bootstrap")
    check(read_app((ROOT / "app-a3.bin").read_bytes()) == 0x80003, "Incorrect update")
    return sums


def prepare():
    check_kit()
    key = load_key(create=True)
    (ROOT / "ota-public.bin").write_bytes(public_bytes(key))
    publish_locally((ROOT / "app-a3.bin").read_bytes(), key)
    print("Offline preparation complete. Nothing was flashed.")


def validate_backup(raw, sums):
    check(len(raw) == 0x400000, "Incomplete backup")
    check(hashlib.sha256(raw[0x8000:0x8c00]).hexdigest() == sums["legacy_table"],
          "Not the supported 0.7.0-beta partition table. No write performed.")
    check(hashlib.sha256(raw[:sums["boot_size"]]).hexdigest() == sums["boot_hash"],
          "Unexpected bootloader. No write performed.")
    app = raw[0x10000:0x10000+2241312]
    check(hashlib.sha256(app).hexdigest() ==
          "1d9324ba085a5aec7275f1e4b6635142988d1629852a8115f38c5bbf95a7afa8",
          "Expected the tested v0.7.0-beta app. No write performed.")


def install(port):
    sums = check_kit()
    key = load_key()
    pub = ROOT / "ota-public.bin"
    check(pub.read_bytes() == public_bytes(key), "Wrong public key. Run prepare.")
    trial = (ROOT / "z2m/wled-c6-00080003.ota").read_bytes()
    check(verify(trial, key.public_key()) == 0x80003 and trial[174:] == (ROOT / "app-a3.bin").read_bytes(),
          "Unexpected trial image. Run prepare.")
    backup = PRIVATE / time.strftime("before-ota-%Y%m%d-%H%M%S.bin")
    check(not backup.exists(), "Backup already exists")
    command = [sys.executable, "-m", "esptool", "--chip", "esp32c6", "--port", port]
    subprocess.run(command + ["--after", "no-reset", "read-flash", "0", "0x400000", str(backup)], check=True)
    print("Keep this private backup:", backup)
    raw = backup.read_bytes()
    validate_backup(raw, sums)
    backup.with_suffix(".bin.sha256").write_text(hashlib.sha256(raw).hexdigest() + "  " + backup.name + "\n", encoding="ascii")
    print("Matched ESP32-C6 0.7.0-beta application, loader and single-slot table.")
    print("Changes flash layout, erases WLED filesystem and installs a1. NVS and Zigbee partitions are excluded.")
    check(input("Type INSTALL to proceed: ").strip() == "INSTALL", "Cancelled, reset the board manually.")
    # Program only the table, OTA state, app0 and the relocated filesystem + public key.
    # Erased bytes prevent mounting stale sectors from the previous filesystem.
    fskey = ROOT / "fs-key.bin"
    fskey.write_bytes(b"\xff" * 0x1a000 + pub.read_bytes().ljust(4096, b"\xff"))
    subprocess.run(command + ["write-flash", "0x8000", str(ROOT / "partitions.bin"),
                    "0xe000", str(ROOT / "boot_app0.bin"), "0x10000", str(ROOT / "app-a1.bin"),
                    "0x3d0000", str(fskey)], check=True)
    print("USB bootstrap complete. Verify version a1 and Zigbee before starting OTA.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    commands.add_parser("prepare")
    commands.add_parser("install").add_argument("--port", required=True)
    commands.add_parser("sign").add_argument("app", type=Path)
    if (args := parser.parse_args()).action == "prepare":
        prepare()
    elif args.action == "install":
        install(args.port)
    else:
        publish_locally(args.app.read_bytes(), load_key())


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        sys.exit(f"Stopped: {error}")
