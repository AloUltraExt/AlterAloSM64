import json
import os
import sys
from hashlib import sha1

BASEROMS_DIR = "baseroms"
CHECKSUMS_FILE = os.path.join(BASEROMS_DIR, "checksums.json")


def main():
    if len(sys.argv) != 2:
        sys.exit(f"Usage: {sys.argv[0]} <version>")

    version = sys.argv[1]
    rom_name = f"baserom.{version}.z64"
    rom_path = os.path.join(BASEROMS_DIR, rom_name)

    if not os.path.isfile(rom_path):
        sys.exit(1)

    with open(CHECKSUMS_FILE, "r") as f:
        checksums = json.load(f)

    expected_sha1 = checksums.get(rom_name)
    if expected_sha1 is None:
        sys.exit(1)

    with open(rom_path, "rb") as f:
        if sha1(f.read()).hexdigest() != expected_sha1:
            sys.exit(1)

    print(rom_path)


if __name__ == "__main__":
    main()
