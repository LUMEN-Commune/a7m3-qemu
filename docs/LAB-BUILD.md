# Current emulator laboratory source (2026-12-04)

The ordinary `./start.sh` and [setup guide](setup.md) describe the inherited 2026-11-04 A7M3 QEMU baseline. The later **v48 PC-only native input experiment** is a reviewed source snapshot under [`lab/`](../lab/), not a newly verified one-command build from a fresh clone. The v48 run used a separately prepared local Linux lab, private firmware-derived root filesystem, generated kernel and dual virtual SD cards. None of those inputs or resulting binaries are distributed here.

## Source map

| Directory | Role |
| --- | --- |
| `lab/observer-v48/` | Exact staged C/H observer sources used to build the v48 `libuiobserve.so` in the PC guest. |
| `lab/runtime/` | The staged `viewer.py`, `camera_test_backend.py`, and bounded `run_guest.py` source. |
| `lab/storage-backend/` | File-backed DriveD, synthetic service and protocol source, source tests and image preparation scripts. |
| `lab/kernel/virtual-card-board.patch` | Generated Linux board patch for MMCI platform data, IRQ 42 and the SD clock. The repository's existing `source/kernel/` patch is its earlier base. |
| [`research/`](../research/) | Native pointer v48, carrier, MENU18 and Fn36 source, parameterized build scripts and synthetic host tests. |
| `lab/transformers/` | Scripts that staged the observer, viewer, backend and guest from earlier local lab baselines. |
| `source/ui/`, `scripts/camera.py` | Four current tracked edits and four new UI headers from the local emulator checkout. |

[`lab/SOURCE-MANIFEST.json`](../lab/SOURCE-MANIFEST.json) lists each copied text file and its SHA-256. The local machine paths in copied source were replaced with `/path/to` placeholders. The scripts still encode historical directory structure and hash-pinned experiment state; the placeholders must be configured against independently prepared inputs before use.

## Inputs and build boundary

The baseline QEMU path requires Linux x86_64, Python, Tk/Pillow/pyelftools, an ARM cross toolchain, Sony's published Linux 3.0.27 source and an **independently acquired ILCE-7M3 4.04 update**. Follow [the baseline setup guide](setup.md) for that older build. Firmware extraction is performed locally by the user; the original application, libraries, resources, kernel image, root filesystem, initramfs and firmware bytes are absent from this repository.

The later v48 chain also requires the following independently produced inputs:

1. A local baseline 159 image with the original firmware-derived files and a source-compatible backend. `lab/transformers/native-path-v1/build_guest.py` pins hashes for this baseline and clones its two virtual cards. This repository has **no public script that creates that exact baseline from a fresh checkout**.
2. A dual-SD QEMU build. The checked-in `source/qemu/` board files match the tested extracted source, and the kernel SD patch is included, but the exact tested dual-SD QEMU binary's full build provenance has not been established.
3. A user-supplied matching original `libgcc_s.so.1` and ARM build environment for `research/native-pointer-runtime-v48/build.ps1`. The research build scripts accept explicit environment variables documented in [`research/README.md`](../research/README.md) and still enforce observed input hashes.
4. Locally regenerated original-response tables if enabling the optional GetPin services. The firmware-derived `camera_pin_getpin_native_table.h`, `effect_getpin_native_table.h`, and `tcub_getpin_native_table.h` are deliberately omitted. The dependent C sources show the interfaces, but those optional services cannot compile until compatible local data is supplied.
5. Current carrier component inputs. The included [`research/carrier-v48/`](../research/carrier-v48/) loader source is the current snapshot, while the historical staging scripts refer to older local carrier and native runtime build trees. No configured carrier or compiled `.so` is distributed.

The source above documents the v48 experiment and permits auditing or adapting its components. It does **not** establish a bitwise-reproducible v48 guest or a working fresh-machine launcher. Do not use `lab/runtime/run_guest.py` until a matching private image manifest and guest have been built and checked: it is a bounded supervisor for that exact prepared case, not an installer.

## What was observed

The tested v48 archive hash was `10dadf1ac6785e6f590efd2849cbaf9b15e871dae42048d91a95a28a9330fc75`. In the isolated PC guest, the native carrier installation completed with phase 3 and error 0. A MyMenu Add tap reached original stock press and release counters, but the page did not change; a passive Fn probe reported parent mismatch (reason 190). Two negative date-footer probes left typed fields unchanged. Confirm, Cancel, edit persistence and PP v48 were not exercised. These results do not imply physical camera support.

No Sony firmware, original ELF/rootfs, virtual or physical SD image, compiled guest component, private UART/QMP/GDB log or original-response table is part of this source snapshot. Existing [license](../LICENSE), [source attribution](../SOURCES.md) and [third-party notices](../THIRD-PARTY.md) remain applicable; review any derived source against its upstream license before redistribution in another project.
