# Step 1 evidence: build setup

**Date:** 2026-12-28

**Result:** passed. The Pi can build kernel modules for its running kernel.

## What was run

On the Pi, the three install commands and the check from step 1 of [docs/development-steps.md](../../docs/development-steps.md).

## Files

| File | What it shows |
|---|---|
| [setup.txt](setup.txt) | Output of the step's check: board model, OS, kernel version, compiler version, and the kernel build folder's Makefile |
| [tools.txt](tools.txt) | Where each tool is installed, the compiler the kernel itself was built with, where the headers live, and the package versions |

## What to notice

- The running kernel is `6.8.0-1064-raspi` and the matching headers package is installed, so `/lib/modules/6.8.0-1064-raspi/build` exists. It is a link to `/usr/src/linux-headers-6.8.0-1064-raspi`.
- The kernel was built with GCC 13.3.0 and the Pi's compiler is GCC 13.3.0. Modules should be built with the same compiler as the kernel.
- `linux-headers-raspi` is at version `6.8.0-1068`, newer than the running kernel. A kernel update to 1068 is available and its headers are already installed.
