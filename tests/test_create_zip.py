#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.

"""Check that create-zip packages a build described by contents.xml."""

import argparse
import os
import subprocess
import tempfile
import zipfile
from pathlib import Path

IMAGE = b"\xa5" * 512


def write_build(build):
    (build / "prog.elf").write_bytes(b"programmer")
    (build / "listed.bin").write_bytes(IMAGE)

    tags = "\n  ".join(
        f'<program SECTOR_SIZE_IN_BYTES="512" filename="{name}.bin" '
        f'label="{name}" num_partition_sectors="1" '
        f'physical_partition_number="0" start_sector="{sector}" '
        'file_sector_offset="0"/>'
        for sector, name in enumerate(["listed", "unlisted"]))
    (build / "rawprogram0.xml").write_text(f"""<?xml version="1.0" ?>
<data>
  {tags}
</data>
""", encoding="ascii")

    (build / "contents.xml").write_text("""<?xml version="1.0" ?>
<contents>
  <builds_flat>
    <build>
      <windows_root_path>./</windows_root_path>
      <linux_root_path>./</linux_root_path>
      <device_programmer>
        <file_name>prog.elf</file_name>
        <file_path>./</file_path>
      </device_programmer>
      <download_file>
        <file_name>listed.bin</file_name>
        <file_path>./</file_path>
      </download_file>
      <partition_file storage_type="ufs">
        <file_name>rawprogram0.xml</file_name>
        <file_path>./</file_path>
      </partition_file>
    </build>
  </builds_flat>
</contents>
""", encoding="ascii")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--builddir", required=True)
    args = parser.parse_args()

    qdl = Path(args.builddir) / ("qdl.exe" if os.name == "nt" else "qdl")

    with tempfile.TemporaryDirectory(prefix="create-zip-") as work:
        build = Path(work) / "build"
        cwd = Path(work) / "cwd"
        archive = Path(work) / "out.zip"
        build.mkdir()
        cwd.mkdir()
        write_build(build)
        cmd = [str(qdl.resolve()), "create-zip", str(archive),
               str(build / "contents.xml")]

        # contents.xml does not list unlisted.bin, and it is nowhere else
        result = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True,
                                timeout=60)
        assert result.returncode == 1, f"exit status {result.returncode}"
        assert "unlisted.bin" in result.stderr + result.stdout, result
        assert not archive.exists(), "archive created without an image"

        for directory in (cwd, build):
            image = directory / "unlisted.bin"
            image.write_bytes(IMAGE)
            subprocess.run(cmd, cwd=cwd, check=True, timeout=60)
            with zipfile.ZipFile(archive) as z:
                images = [n for n in z.namelist() if z.read(n) == IMAGE]
            assert len(images) == 2, f"images missing: {images}"
            image.unlink()
            archive.unlink()


if __name__ == "__main__":
    main()
