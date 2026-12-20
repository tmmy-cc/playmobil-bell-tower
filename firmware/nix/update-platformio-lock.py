#!/usr/bin/env python3
"""Writes platformio-lock.json: download URL and SHA-256 of each PlatformIO package the firmware build needs.

The Nix build fetches these archives with fetchurl and runs PlatformIO offline. Run this script after changing a
version below; it reads the PlatformIO registry and needs network access.
"""

import json
import pathlib
import urllib.request

# The platform from platformio.ini and the packages it installs for `pio run` with the Arduino framework; the platform
# declares both esptools mandatory, also for a build without upload.
PACKAGES = [
    ("platform", "espressif8266", "4.2.1"),
    ("tool", "framework-arduinoespressif8266", "3.30102.0"),
    ("tool", "toolchain-xtensa", "2.100300.220621"),
    ("tool", "tool-esptool", "1.413.0"),
    ("tool", "tool-esptoolpy", "1.30000.201119"),
    ("tool", "tool-scons", "4.41101.0"),
]

# Nix system -> PlatformIO system name.
SYSTEMS = {
    "aarch64-darwin": "darwin_arm64",
    "aarch64-linux": "linux_aarch64",
    "x86_64-linux": "linux_x86_64",
}

REGISTRY = "https://api.registry.platformio.org/v3/packages/platformio"


def files_of(kind, name, version):
    with urllib.request.urlopen(f"{REGISTRY}/{kind}/{name}", timeout=30) as reply:
        manifest = json.load(reply)
    for release in manifest["versions"]:
        if release["name"] == version:
            return manifest["id"], release["files"]
    raise SystemExit(f"{name} {version} is not in the registry")


def main():
    lock = {}
    for kind, name, version in PACKAGES:
        package_id, files = files_of(kind, name, version)
        archives = {}
        for nix_system, pio_system in SYSTEMS.items():
            match = next((f for f in files if "*" in f["system"] or pio_system in f["system"]), None)
            if match is None:
                raise SystemExit(f"{name} {version} has no archive for {pio_system}")
            archives[nix_system] = {"url": match["download_url"], "sha256": match["checksum"]["sha256"]}
        lock[name] = {"type": kind, "id": package_id, "version": version, "archives": archives}
    path = pathlib.Path(__file__).with_name("platformio-lock.json")
    path.write_text(json.dumps(lock, indent=2, sort_keys=True) + "\n")
    print(f"wrote {path}")


if __name__ == "__main__":
    main()
