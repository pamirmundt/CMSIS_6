#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Emulate a debugger updating VIO memory in an optimized Linux host program."""

from pathlib import Path
import select
import subprocess
import sys
import time


def user_ticks(pid):
    # Fields 1 and 2 may include spaces. Field 14 is the user CPU time.
    fields = Path(f"/proc/{pid}/stat").read_text().rsplit(") ", 1)[1].split()
    return int(fields[11])


def observe(executable, field):
    child = subprocess.Popen(
        [executable, field], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
    )
    try:
        if not select.select([child.stdout], [], [], 5)[0]:
            raise RuntimeError("VIO test did not publish its input address")
        address = int(child.stdout.readline().strip(), 16)
        start = user_ticks(child.pid)
        deadline = time.monotonic() + 5
        # Ensure the child has actually run in its polling loop before writing.
        while user_ticks(child.pid) - start < 2:
            if time.monotonic() >= deadline:
                raise RuntimeError("VIO polling loop did not run")
            time.sleep(0.001)
        value = (1).to_bytes(4, sys.byteorder)
        with open(f"/proc/{child.pid}/mem", "r+b", buffering=0) as memory:
            memory.seek(address)
            memory.write(value)
            memory.seek(address)
            if memory.read(4) != value:
                raise RuntimeError("Could not verify the external memory update")
        output, errors = child.communicate(timeout=5)
        if child.returncode != 0 or output.strip() != "updated":
            raise RuntimeError(f"VIO {field} update failed: {output!r} {errors!r}")
        print(f"VIO {field} observed the external input update")
    finally:
        if child.poll() is None:
            child.kill()
            child.communicate()


if __name__ == "__main__":
    executable = str(Path(sys.argv[1]).resolve())
    subprocess.run([executable], check=True, timeout=5)
    for field in ("signal", "value"):
        observe(executable, field)
