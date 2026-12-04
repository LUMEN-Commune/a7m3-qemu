"""Build one private full-system PC image in the existing lab without launching it."""

import gzip
import json
import mmap
import os
from pathlib import Path
import shutil
import stat
import subprocess
import sys
import tempfile


WORK = Path("/project/work")
HERE = Path(__file__).resolve().parent
BASE = WORK / "capture-id-test-159"
TARGET = WORK / "a7-emulator-native-path-v1"
ARCHIVE = "capture-id-test.cpio"
COMPILER = WORK / "armv7-eabihf--glibc--stable-2020.08-1/bin/arm-linux-gcc"
BACKEND = Path("/delivery/test-backend")
sys.path.insert(0, str(BACKEND))
from prepare_pc_sensor_from_baseline import archive_members, digest, package_initramfs, publish, require, rewrite_archive, sha


PARENT_ARCHIVE = "ca37bf55de8112dbe2a67b677003584e20a5c6bcbcdb7f053d5f48c1e96e6cdb"
PARENT_MANIFEST = "1c6c2fd77ef15af47b16c0dc9b4bdb5674f2d254d6e33fd8cd5cde1c2b23f52b"
PARENT_LAUNCHER = "442bd283036cdbf5891b66727579e1273d613c127078be466a39dd3466a33558"
PARENT_OBSERVER = "b3585612718df5b0506b087e94b9deda0922ae6f2f2b35f56a1c1972dcf41612"
STOCK_GCC = "8ab22d639f46c7ed5b3639311011af2883e74d42233a9fdba09d24ac26d77a58"
CARRIER_PATH = "usr/lib/liba7_pc_native_carrier.so"
RENDERER = "usr/lib/libuiobserve.so"
COMPILE = ["-shared", "-fPIC", "-O2", "-Wall", "-Wextra", "-Werror"]


def compile_observer(source, output):
    subprocess.run([COMPILER, *COMPILE, "-o", output, "ui-observe.c", "-ldl", "-pthread"],
                   cwd=source, check=True)
    return sha(output)


def bind_launcher(launcher, previous, target):
    require(launcher.count(str(previous)) == 1, f"Launcher entry differs: {previous}")
    return launcher.replace(str(previous), str(target), 1)


def clone_cards(stage, manifest, launcher):
    records = []
    target_dir = stage / "cards"
    target_dir.mkdir()
    require(set(manifest["virtual_sd_cards"]) == {"1", "2"}, "Private image requires two cards")
    for slot, record in manifest["virtual_sd_cards"].items():
        source = BASE / "cards" / f"slot{slot}.img"
        dest = target_dir / source.name
        final = TARGET / "cards" / source.name
        require(record["path"] == str(source), f"Card {slot} baseline path differs")
        original = source.stat()
        subprocess.run(["cp", "--reflink=auto", "--sparse=always", "--", source, dest], check=True)
        copied_sha = sha(dest)
        source_sha = sha(source)
        current = source.stat()
        require(not source.samefile(dest) and source_sha == copied_sha and
                original.st_size == current.st_size == dest.stat().st_size == record["bytes"] and
                original.st_mtime_ns == current.st_mtime_ns, f"Card {slot} clone diverged")
        launcher = bind_launcher(launcher, source, final)
        record["path"] = str(final)
        if manifest["virtual_sd_card"]["path"] == str(source):
            manifest["virtual_sd_card"]["path"] = str(final)
        records.append({"slot": slot, "parent": str(source), "private": str(final), "sha256": copied_sha,
                        "source_inode": original.st_ino, "private_inode": dest.stat().st_ino})
    require(len({row[key] for row in records for key in ("source_inode", "private_inode")}) == 4,
            "SD paths share inodes")
    return launcher, records


def replace_members(plain, stage, sources, proof):
    changes = {}
    with plain.open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as blob:
        before = archive_members(blob)
        proof["baseline_members_including_trailer"] = len(before)
        require(CARRIER_PATH not in before and digest(before["lib/libgcc_s.so.1"].content(blob)) ==
                sha(BASE / "rootfs/lib/libgcc_s.so.1") == STOCK_GCC, "Stock libgcc differs")
        proof["runtime_libgcc_sha256"] = STOCK_GCC
        for relative, spec in sorted(sources.items()):
            payload = (HERE / spec["source"]).read_bytes()
            require(digest(payload) == spec["sha256"], f"Staged payload differs: {relative}")
            destination = stage / "rootfs" / relative
            if relative in before:
                archive_source = before[relative]
                original = BASE / "rootfs" / relative
                require(archive_source.header[4] == 1 and stat.S_ISREG(archive_source.header[1]) and
                        not original.is_symlink() and not destination.is_symlink() and
                        not os.path.samefile(original, destination) and destination.stat().st_nlink == 1 and
                        archive_source.content(blob) == destination.read_bytes() and
                        digest(archive_source.content(blob)) == spec["old_sha256"] == sha(original),
                        f"Baseline rootfs/CPIO differs: {relative}")
                timestamps = destination.stat()
                destination.write_bytes(payload)
                os.utime(destination, ns=(timestamps.st_atime_ns, timestamps.st_mtime_ns))
            else:
                require(relative == CARRIER_PATH, f"Unexpected new payload path: {relative}")
                with destination.open("xb") as handle:
                    handle.write(payload)
                destination.chmod(0o644)
            require(sha(destination) == spec["sha256"], f"Private rootfs readback differs: {relative}")
            changes[relative] = payload
        rewrite_archive(blob, before, changes, {CARRIER_PATH: 0o644}, [], stage / ARCHIVE)
    proof["archive_member_validation"] = "All unchanged member records, hardlinks and device nodes compared byte-for-byte"


def main():
    global TARGET
    if sys.argv[1:] == ["--retry"]:
        TARGET = WORK / "a7-emulator-native-path-v1-retry"
    elif sys.argv[1:]:
        raise ValueError("Unsupported private build mode")
    require(not os.path.lexists(TARGET), f"Private target already exists: {TARGET}")
    require(sha(BASE / "image-result.json") == PARENT_MANIFEST and
            sha(BASE / "start-test-backend.sh") == PARENT_LAUNCHER, "Baseline manifest or launcher differs")
    manifest = json.loads((BASE / "image-result.json").read_text())
    require(str(BASE) == manifest["output"] and sha(BASE / ARCHIVE) == manifest["archive_sha256"] ==
            PARENT_ARCHIVE, "Frozen 159 archive differs")
    plan = json.loads((HERE / "build-plan.json").read_text())
    proof = {
        "scope": "PC-only stock 4.04 with exact configured resident carrier and original widget input queue",
        "baseline_archive_sha256": PARENT_ARCHIVE, "baseline_manifest_sha256": PARENT_MANIFEST,
        "baseline_launcher_sha256": PARENT_LAUNCHER, "observer_compiler": str(COMPILER),
        "observer_compiler_version": subprocess.check_output([COMPILER, "--version"], text=True).splitlines()[0],
        "carrier": plan["carrier"],
    }
    with tempfile.TemporaryDirectory(prefix=".a7-emulator-native-path-v1-", dir=WORK) as temporary:
        temporary = Path(temporary)
        stock_rebuild = temporary / "pristine-observer.so"
        proof["baseline_observer_rebuilt_sha256"] = compile_observer(HERE / "pristine-observer", stock_rebuild)
        require(proof["baseline_observer_rebuilt_sha256"] == PARENT_OBSERVER,
                "Pristine observer source does not reproduce the pinned image-159 artifact")
        print("Pinned 159 and byte-identical observer rebuild verified.", flush=True)

        # Place compiler output in this private build source directory to allow an
        # independent inspection even if subsequent archive verification fails.
        rebuilt = HERE / "native-observer.so"
        require(not rebuilt.exists(), "Observer output already exists")
        observer_sha = compile_observer(HERE / "observer", rebuilt)
        observer_binary = rebuilt.read_bytes()
        require(all(symbol not in observer_binary for symbol in
                    (b"a7m3_fnq_drag_pointer\0", b"a7m3_fnq_pointer\0",
                     b"a7m3_menu_categorized_pointer\0", b"a7m3_fnq_detail_tick\0")),
                "Direct PC-only pointer or tick symbol remains")
        proof["observer"] = {"sha256": observer_sha, "byte_size": rebuilt.stat().st_size,
                             "direct_component_calls": False, "render_code_mappings_restored_rx": True}
        plan["members"][RENDERER] = {"source": "native-observer.so", "sha256": observer_sha,
                                    "old_sha256": PARENT_OBSERVER}
        proof["changed_guest_paths"] = {"/" + path: value for path, value in sorted(plan["members"].items())}
        print("Native observer compiled with direct pointer and tick paths absent.", flush=True)

        stage = temporary / "image"
        stage.mkdir()
        plain = temporary / "baseline.newc"
        with gzip.open(BASE / ARCHIVE, "rb") as source, plain.open("xb") as destination:
            shutil.copyfileobj(source, destination, 1024 * 1024)
        require(sha(plain) == manifest["archive_uncompressed_sha256"], "Verified baseline newc differs")
        subprocess.run(["cp", "-a", "--reflink=auto", "--", BASE / "rootfs", stage / "rootfs"], check=True)
        replace_members(plain, stage, plan["members"], proof)
        manifest.update(package_initramfs(stage / ARCHIVE, True))
        print("CPIO replacements and compressed round trip verified.", flush=True)

        launcher = bind_launcher((BASE / "start-test-backend.sh").read_text(), BASE / ARCHIVE, TARGET / ARCHIVE)
        launcher, proof["cards"] = clone_cards(stage, manifest, launcher)
        launch_path = stage / "start-test-backend.sh"
        launch_path.write_text(launcher)
        launch_path.chmod(0o755)
        proof["launcher_sha256"] = sha(launch_path)
        for name in ("viewer.py", "camera_test_backend.py"):
            shutil.copy2(HERE / name, stage / name)
        shutil.copy2(BASE / "device-checks.json", stage / "device-checks.json")

        manifest["output"] = str(TARGET)
        manifest["scope"] = proof["scope"]
        manifest["baseline_menu_candidate"] = manifest.pop("menu_candidate")
        manifest["menu_candidate"] = None
        for relative, data in plan["members"].items():
            manifest["image_library_sha256"][Path(relative).name] = data["sha256"]
        manifest["pc_observer"].update(override=str(TARGET / "rootfs" / RENDERER),
                                        image_sha256=observer_sha,
                                        native_path_v1=True)
        manifest["pc_native_path"] = proof
        manifest_path = stage / "image-result.json"
        manifest_path.write_text(json.dumps(manifest, indent=2) + "\n")
        proof["manifest_sha256"] = sha(manifest_path)
        proof["archive_sha256"] = manifest["archive_sha256"]
        proof["archive_uncompressed_sha256"] = manifest["archive_uncompressed_sha256"]
        (stage / "build-proof.json").write_text(json.dumps(proof, indent=2) + "\n")
        publish(stage, TARGET)
    print(json.dumps({"target": str(TARGET), **proof}, indent=2), flush=True)


if __name__ == "__main__":
    main()
