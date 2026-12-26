#!/usr/bin/env python3
"""Install YORB's MBR boot code into a disk-image file without erasing partitions."""

import argparse
import os
import stat
from pathlib import Path


def patch_image(image_path: Path, mbr_path: Path) -> None:
    image_stat = image_path.stat()
    if not stat.S_ISREG(image_stat.st_mode):
        raise ValueError("refusing to patch anything except a regular disk-image file")
    if image_stat.st_size < 512:
        raise ValueError("disk image must be at least 512 bytes")

    boot = mbr_path.read_bytes()
    if len(boot) != 512:
        raise ValueError("YORB MBR input must be exactly 512 bytes")
    if boot[510:512] != b"\x55\xaa":
        raise ValueError("YORB MBR input has no 0xAA55 signature")

    with image_path.open("r+b") as image:
        old = image.read(512)
        if len(old) != 512:
            raise ValueError("could not read the image's first sector")
        # Replace only executable boot code; retain the existing four
        # partition entries and write the standard MBR signature.
        patched = boot[:446] + old[446:510] + b"\x55\xaa"
        image.seek(0)
        image.write(patched)
        image.flush()
        os.fsync(image.fileno())


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", required=True, type=Path, help="disk-image file to patch")
    parser.add_argument("--mbr", required=True, type=Path, help="build/yorb-mbr.bin")
    args = parser.parse_args()
    try:
        patch_image(args.image, args.mbr)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(f"Installed YORB MBR boot code in {args.image} (partition table preserved).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
