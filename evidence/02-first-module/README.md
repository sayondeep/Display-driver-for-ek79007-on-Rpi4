# Step 2 evidence: first module

**Date:** 2026-12-28

**Result:** passed. The `hello` module built, loaded, logged, and unloaded.

## What was run

On the Pi, the commands from step 2 of [docs/development-steps.md](../../docs/development-steps.md), on the code in [01-hello/](../../01-hello/). The folder was named `hello/` when this was run, which is why the saved output shows that path.

## Files

| File | What it shows |
|---|---|
| [build.txt](build.txt) | The build: compile, generate the metadata file, link `hello.ko` |
| [modinfo.txt](modinfo.txt) | The module's metadata, including its kernel version stamp (`vermagic`) |
| [lsmod.txt](lsmod.txt) | The module listed while loaded: 12288 bytes, used by nothing |
| [dmesg.txt](dmesg.txt) | The kernel log: `hello: loaded`, then `hello: unloaded` 42 seconds later |
| [signature-check.txt](signature-check.txt) | A follow-up check on why an expected warning did not appear |

## What to notice

- `vermagic` reads `6.8.0-1064-raspi SMP preempt mod_unload modversions aarch64`. The kernel compares the build options in this stamp with its own before loading a module. It skips the version number and relies on symbol checksums instead, as step 3 showed.
- The build prints two messages that look like problems and are not:
  - "the compiler differs from the one used to build the kernel". Both are GCC 13.3.0. The kernel was built with a cross-compiler named `aarch64-linux-gnu-gcc-13` from one package revision earlier, and the check compares the full name and version text.
  - "Skipping BTF generation ... due to unavailability of vmlinux". BTF is optional debugging type information. Generating it needs the full kernel image, which the headers package does not include.
- The expected "module verification failed" warning did not appear for `hello`. The kernel prints it only once per boot, and it had already printed it at 34 seconds for `vc_sm_cma`, an unsigned module that Ubuntu ships. `hello.ko` is unsigned, as the last lines of `signature-check.txt` show.
- The taint value 13312 is three flags added together: 1024 (a staging driver is loaded), 4096 (an out-of-tree module was loaded) and 8192 (an unsigned module was loaded). The 4096 is ours.
