"""Derive a PC sensor initramfs from a frozen two-card QEMU baseline."""
import argparse
import ctypes
from dataclasses import dataclass
import gzip
import hashlib
import json
import mmap
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile

from prepare_pc_audio_from_baseline import ARCHIVE, WORK, sha


BASELINES = {
    134: {"archive": "748e22bd2ac6bbce5e883103e29d0be7131d3dca25d3c16ddb6e8f676e1f74c0",
          "manifest": "fa1ece947a992f40b9b86cf510e5b98c5f24bcb6bb8f96f6e8fd51b890dac707",
          "launcher": "51f9bf570750cff1a0521170b22c52a28e2350e18594b80de1ca78544a31136a"},
    139: {"archive": "23a2f48be3aaa1e3a8c255cce13457d101bda14d0a828ebfde021663aef86fa4",
          "manifest": "549ef58091ffad3ad00f7fb0003a5d9696a5c5375b849dea121b049afe277476",
          "launcher": "9172ce60be7afad728784f5d09e6ada1a00e632fc348958ac273182d67a4ec61"},
}
INIT = "/usr/bin/a7-pc-sensor-init"
RENDERER = "/usr/lib/libuiobserve.so"
ASSETS = "/usr/share/a7-pc-sensor"
REQUIRED = {INIT, *(ASSETS + "/" + name for name in ("frame.rggb12le", "preview.ppm", "manifest.json"))}
ALLOWED = {
    INIT: 0o755, "/usr/bin/a7-pc-sensor-read": 0o755, "/usr/bin/a7-pc-sensor-rgb": 0o755,
    "/usr/kmod/a7_pc_sensor.ko": 0o644,
    **{entry: 0o644 for entry in REQUIRED if entry.startswith(ASSETS + "/")},
    RENDERER: None,  # replacement only; retain the archive's existing mode and ownership
}
ANCHOR = b"echo A7M3_PC_KASHA_READBACK\n"
CALL = (INIT + " || exit 1\n").encode()
QEMU = "/opt/a7-dual-sd/bin/qemu-system-arm.dual-sd"
KERNEL = "/opt/a7-dual-sd/kernel/Image.dual-sd"
KERNEL_SHA = "38c9b9155c4699fcb83bba211426ebd73ec4e832973b69f7004d0b6b1f0eee0a"
VMLINUX_SHA = "fff8b1ed4acfa13eb1bc0c36b4fd260fd71e4010ea5fd7a8e8d69d653b73ec1c"


def require(test, message):
    if not test:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify_digest(value):
    require(isinstance(value, str) and re.fullmatch(r"[0-9a-f]{64}", value),
            "Expected lower-case SHA-256")
    return value


@dataclass(frozen=True)
class Member:
    name: str
    header: tuple
    start: int
    data: int
    end: int

    def content(self, blob):
        return blob[self.data:self.data+self.header[6]]


def archive_members(blob):
    """Index the original ASCII newc in place, including hard links and device nodes."""
    offset = 0
    entries = {}
    while True:
        head = blob[offset:offset+110]
        require(len(head) == 110 and head[:6] == b"070701" and
                re.fullmatch(b"[0-9A-Fa-f]{104}", head[6:]), "Expected an uncompressed newc archive")
        fields = tuple(int(head[i:i+8], 16) for i in range(6, 110, 8))
        size, namesize = fields[6], fields[11]
        require(1 <= namesize <= 4096, "Invalid newc name length")
        rawname = blob[offset+110:offset+110+namesize]
        require(len(rawname) == namesize and rawname[-1:] == b"\0" and b"\0" not in rawname[:-1],
                "Invalid newc name")
        name = rawname[:-1].removeprefix(b"./").decode("utf-8", "surrogateescape")
        require(name and (name == "." or all(part not in ("", ".", "..") for part in name.split("/"))),
                "Invalid newc path")
        begin = (offset+110+namesize+3) & ~3
        end = (begin+size+3) & ~3
        require(end <= len(blob) and name not in entries, "Truncated or duplicate newc member")
        entries[name] = Member(name, fields, offset, begin, end)
        if name == "TRAILER!!!":
            require(size == 0 and not any(blob[end:]), "Unexpected data after the newc trailer")
            return entries
        offset = end


def append_new(stream, name, mode, inode, payload=b""):
    text = name.encode() + b"\0"
    is_directory = stat.S_ISDIR(mode)
    fields = (inode, mode, 0, 0, 2 if is_directory else 1, 0, len(payload), 0, 0, 0, 0, len(text), 0)
    stream.write(b"070701" + b"".join(f"{v:08x}".encode() for v in fields) + text)
    stream.write(b"\0" * (-stream.tell() % 4))
    stream.write(payload)
    stream.write(b"\0" * (-stream.tell() % 4))


def rewrite_archive(blob, old, changes, modes, directories, destination):
    new_ino = max(m.header[0] for m in old.values()) + 1
    with destination.open("xb") as out:
        for name, member in old.items():
            if name == "TRAILER!!!":
                break
            if name not in changes:
                out.write(blob[member.start:member.end])
                continue
            payload = changes[name]
            header = bytearray(blob[member.start:member.data])
            header[54:62] = f"{len(payload):08x}".encode()
            out.write(header)
            out.write(payload)
            out.write(b"\0" * (-out.tell() % 4))
        for name in directories:
            append_new(out, name, stat.S_IFDIR | 0o755, new_ino)
            new_ino += 1
        for name in sorted(changes.keys() - old.keys()):
            append_new(out, name, stat.S_IFREG | modes[name], new_ino, changes[name])
            new_ino += 1
        trailer = old["TRAILER!!!"]
        out.write(blob[trailer.start:trailer.end])
        out.write(b"\0" * (-out.tell() % 512))
    with destination.open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as built:
        result = archive_members(built)
        require(set(result) == set(old) | set(changes) | set(directories), "Archive member set changed")
        for name, member in result.items():
            if name in changes:
                require(member.content(built) == changes[name] and stat.S_ISREG(member.header[1]),
                        f"Archive payload readback differs: {name}")
                if name in old:
                    expected = list(old[name].header)
                    expected[6] = len(changes[name])
                    require(tuple(expected) == member.header, f"Replacement metadata differs: {name}")
            elif name in old:
                prior = old[name]
                require(blob[prior.start:prior.end] == built[member.start:member.end],
                        f"Unmodified newc member differs: {name}")
            else:
                require(stat.S_ISDIR(member.header[1]), f"Invalid new directory: {name}")


def load_stage(stage, plan):
    stage = stage.resolve(strict=True)
    spec = json.loads(plan.read_text(encoding="utf-8"))
    require(set(spec) == {"files"} and isinstance(spec["files"], list), "Expected a files list")
    payloads, modes, replacements = {}, {}, {}
    for row in spec["files"]:
        require(isinstance(row, dict) and set(row) in (
            {"guest", "source", "sha256", "mode"}, {"guest", "source", "sha256", "mode", "replace_sha256"}),
            "Unknown or missing stage file fields")
        name = row["guest"]
        require(name in ALLOWED and name not in payloads, f"Unlisted or duplicate guest file: {name}")
        require(isinstance(row["source"], str) and all(re.fullmatch(r"[A-Za-z0-9_.-]+", part)
                and part not in (".", "..") for part in row["source"].split("/")), "Invalid staged filename")
        source = (stage / row["source"]).resolve(strict=True)
        require(source.is_relative_to(stage) and source.is_file() and source.stat().st_size <= 32*1024**2,
                f"Unbounded input: {source}")
        data = source.read_bytes()
        require(digest(data) == verify_digest(row["sha256"]), f"Stage hash differs: {name}")
        require(isinstance(row["mode"], str) and re.fullmatch(r"0[0-7]{3}", row["mode"]),
                "Expected a four-digit octal mode")
        mode = int(row["mode"], 8)
        require(mode == ALLOWED[name] if ALLOWED[name] else mode in (0o644, 0o755), f"Invalid mode: {name}")
        require(("replace_sha256" in row) == (name == RENDERER), f"Unexpected add/replace policy: {name}")
        if name == RENDERER:
            replacements[name] = verify_digest(row["replace_sha256"])
        payloads[name], modes[name] = data, mode
    require(REQUIRED <= set(payloads), "Missing required PC sensor assets or init script")
    require(payloads[INIT].startswith(b"#!/bin/sh\n") and b"\r" not in payloads[INIT], "Expected LF shell script")
    fixture = json.loads(payloads[ASSETS+"/manifest.json"])
    require((fixture["width"], fixture["height"]) == (640, 480), "Unexpected sensor geometry")
    for key, filename, size in (("raw", "frame.rggb12le", 614400), ("preview", "preview.ppm", 921615)):
        asset = payloads[ASSETS+"/"+filename]
        require(fixture[key]["file"] == filename and len(asset) == size == fixture[key]["size_bytes"]
                and digest(asset) == fixture[key]["sha256"], f"Sensor asset disagrees with manifest: {key}")
    require(payloads[ASSETS+"/preview.ppm"].startswith(b"P6\n640 480\n255\n") and
            (fixture["raw"]["cfa"], fixture["raw"]["stride_bytes"], fixture["raw"]["black_level"],
             fixture["raw"]["white_level"]) == ("RGGB", 1280, 64, 4095), "Unsupported PC sensor encoding")
    return payloads, modes, replacements


def check_inputs(old, blob, root, payloads, modes, replacements):
    def existing(name):
        record = old[name]
        path = root/name
        require(path.resolve() == path and path.is_file() and stat.S_ISREG(record.header[1]) and
                record.header[4] == 1 and path.stat().st_nlink == 1, f"Expected ordinary single-link file: {name}")
        data = record.content(blob)
        require(path.read_bytes() == data, f"Archive and rootfs disagree: {name}")
        return data

    base_init = existing("init")
    require(base_init.count(ANCHOR) == 1 and INIT.encode() not in base_init, "Unexpected baseline init")
    changes = {"init": base_init.replace(ANCHOR, CALL + ANCHOR)}
    for guest, data in payloads.items():
        name = guest[1:]
        dest = root/name
        require(dest.resolve() == dest, f"Guest path contains a symbolic link: {guest}")
        if guest in replacements:
            require(digest(existing(name)) == replacements[guest] and
                    stat.S_IMODE(old[name].header[1]) == modes[guest], f"Baseline replacement differs: {guest}")
        else:
            require(name not in old and not os.path.lexists(dest), f"Expected a new guest path: {guest}")
        changes[name] = data
    dirs = []
    for guest in payloads:
        parent = str(Path(guest[1:]).parent)
        if parent in old:
            require(stat.S_ISDIR(old[parent].header[1]) and (root/parent).is_dir(), f"Invalid parent: {parent}")
        else:
            require(parent == ASSETS[1:] and not os.path.lexists(root/parent)
                    and stat.S_ISDIR(old["usr/share"].header[1]), f"Missing required parent: {parent}")
            if parent not in dirs:
                dirs.append(parent)
    return changes, dirs


def publish(folder, target):
    # Plain POSIX rename may replace an existing empty directory.
    library = ctypes.CDLL(None, use_errno=True)
    result = library.renameat2(-100, os.fsencode(folder), -100, os.fsencode(target), 1)
    if result:
        error = ctypes.get_errno()
        raise OSError(error, os.strerror(error), str(target))


def package_initramfs(archive, compress):
    original_hash = sha(archive)
    original_size = archive.stat().st_size
    info = {"archive_compression": "none", "archive_uncompressed_sha256": original_hash,
            "archive_uncompressed_bytes": original_size, "archive_sha256": original_hash,
            "archive_bytes": original_size}
    if not compress:
        return info
    with tempfile.TemporaryDirectory(prefix=".gzip-check-", dir=archive.parent) as tmp:
        zipped = Path(tmp)/"initramfs.gz"
        with archive.open("rb") as src, zipped.open("xb") as out:
            with gzip.GzipFile(filename="", mode="wb", compresslevel=6, fileobj=out, mtime=0) as encoder:
                shutil.copyfileobj(src, encoder, length=1024*1024)
        unpacked = Path(tmp)/"roundtrip.newc"
        with gzip.open(zipped, "rb") as decoder, unpacked.open("xb") as dest:
            shutil.copyfileobj(decoder, dest, length=1024*1024)
        require(unpacked.stat().st_size == original_size and sha(unpacked) == original_hash,
                "Complete gzip round-trip differs from the verified newc")
        with archive.open("rb") as src, unpacked.open("rb") as restored:
            with mmap.mmap(src.fileno(), 0, access=mmap.ACCESS_READ) as before, \
                    mmap.mmap(restored.fileno(), 0, access=mmap.ACCESS_READ) as after:
                require(archive_members(before) == archive_members(after), "Restored newc members differ")
        zipped_hash = sha(zipped)
        info.update(archive_compression="gzip", archive_gzip_sha256=zipped_hash,
                    archive_sha256=zipped_hash, archive_bytes=zipped.stat().st_size)
        # Both paths belong to this unpublished build. Keep the launcher's verified target name.
        os.replace(zipped, archive)
    return info


def prepare(args):
    require(141 <= args.number <= 399, "Expected an unused PC sensor image number 141..399")
    pins = BASELINES[args.base]
    source = WORK/f"capture-id-test-{args.base}"
    target = WORK/f"capture-id-test-{args.number}"
    if os.path.lexists(target):
        raise FileExistsError(target)
    payloads, modes, replacements = load_stage(args.stage, args.plan)
    manifest_file = source/"image-result.json"
    require(sha(manifest_file) == pins["manifest"] and sha(source/"start-test-backend.sh") == pins["launcher"],
            "Frozen baseline manifest or launcher differs")
    manifest = json.loads(manifest_file.read_text())
    card_record = json.loads((source/"virtual-card-build.json").read_text())
    require(card_record["image"] == args.base and card_record["image_result_sha256"] == pins["manifest"],
            "Baseline storage build does not match its manifest")
    require(manifest["output"] == str(source) and manifest["archive_sha256"] == pins["archive"] and
            sha(source/ARCHIVE) == pins["archive"] and set(manifest["virtual_sd_cards"]) == {"1", "2"} and
            manifest["dual_sd_qemu"]["path"] == QEMU, "Frozen dual-card baseline differs")
    require(sha(Path(QEMU)) == manifest["dual_sd_qemu"]["sha256"] and sha(Path(KERNEL)) == KERNEL_SHA
            and sha(Path(manifest["pc_kernel_vmlinux"])) == VMLINUX_SHA, "Baseline kernel or emulator differs")
    launcher = (source/"start-test-backend.sh").read_text()
    require(launcher.count(f" -initrd {source/ARCHIVE} ") == 1 and launcher.count(f" -kernel {KERNEL} ") == 1
            and f"exec {QEMU} " in launcher, "Unexpected QEMU launcher")
    for card in manifest["virtual_sd_cards"].values():
        require(Path(card["path"]).is_file() and Path(card["path"]).stat().st_size == card["bytes"] and
                f"-drive if=sd,index={card['drive_index']},file={card['path']},format=raw" in launcher,
                "Expected both baseline card drives")
    # Pin optional, independent kernel pair into the published image directory.
    kernel_params = (args.kernel, args.kernel_sha256, args.vmlinux, args.vmlinux_sha256)
    require(all(kernel_params) or not any(kernel_params), "Provide both kernel files and their SHA-256s")
    if all(kernel_params):
        for path, fingerprint in ((args.kernel, args.kernel_sha256), (args.vmlinux, args.vmlinux_sha256)):
            require(path.is_file() and sha(path) == verify_digest(fingerprint), f"Kernel input differs: {path}")
    launcher = launcher.replace(f" -initrd {source/ARCHIVE} ", f" -initrd {target/ARCHIVE} ")
    with tempfile.TemporaryDirectory(prefix=".a7-sensor-", dir=WORK) as tmp:
        folder = Path(tmp)/"prepared"
        folder.mkdir()
        root = folder/"rootfs"
        subprocess.run(["cp", "-a", "--reflink=auto", str(source/"rootfs"), str(root)], check=True)
        with (source/ARCHIVE).open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as blob:
            old = archive_members(blob)
            original_observer = digest(old[RENDERER[1:]].content(blob))
            require(original_observer == manifest["pc_observer"]["image_sha256"] ==
                    card_record["observer_sha256"] == sha(source/"rootfs"/RENDERER[1:]),
                    "Selected baseline observer differs across archive, rootfs or manifests")
            changes, dirs = check_inputs(old, blob, root, payloads, modes, replacements)
            new_modes = {guest[1:]: mode for guest, mode in modes.items()}
            rewrite_archive(blob, old, changes, new_modes, dirs, folder/ARCHIVE)
            for directory in dirs:
                (root/directory).mkdir()
                (root/directory).chmod(0o755)
            for name, data in changes.items():
                path = root/name
                if name in old:
                    require(not path.samefile(source/"rootfs"/name), "Rootfs copy shares baseline inode")
                    path.write_bytes(data)
                else:
                    with path.open("xb") as output:
                        output.write(data)
                mode = stat.S_IMODE(old[name].header[1]) if name in old else new_modes[name]
                mtime = old[name].header[5] if name in old else 0
                path.chmod(mode)
                os.utime(path, (mtime, mtime))
                require(path.read_bytes() == data and stat.S_IMODE(path.stat().st_mode) == mode
                        and int(path.stat().st_mtime) == mtime, f"Rootfs output differs: {name}")
            for directory in dirs:
                os.utime(root/directory, (0, 0))
        if all(kernel_params):
            kernel_dir = folder/"pc-kernel"
            kernel_dir.mkdir()
            for name, path, fingerprint in (("Image", args.kernel, args.kernel_sha256),
                                             ("vmlinux", args.vmlinux, args.vmlinux_sha256)):
                built = kernel_dir/name
                shutil.copyfile(path, built)
                require(sha(built) == fingerprint, f"Kernel output differs: {name}")
            launcher = launcher.replace(f" -kernel {KERNEL} ", f" -kernel {target/'pc-kernel/Image'} ")
            manifest["pc_kernel_vmlinux"] = str(target/"pc-kernel/vmlinux")
        new_launcher = folder/"start-test-backend.sh"
        new_launcher.write_text(launcher)
        new_launcher.chmod(0o755)
        if RENDERER in replacements:
            observer = manifest["pc_observer"]
            require(observer["image_sha256"] == replacements[RENDERER], "PC observer baseline identity differs")
            observer["pc_sensor_parent_image_sha256"] = observer["image_sha256"]
            observer["image_sha256"] = digest(payloads[RENDERER])
            observer["override"] = str(target/"rootfs"/RENDERER[1:])
        manifest["pc_virtual_sensor"] = {
            "base_image": args.base, "base_archive_sha256": pins["archive"], "init_command": CALL.decode().strip(),
            "guest_file_sha256": {guest: digest(data) for guest, data in payloads.items()},
            "replacement_base_sha256": replacements,
            "kernel": {"kernel_sha256": args.kernel_sha256, "vmlinux_sha256": args.vmlinux_sha256}
                      if all(kernel_params) else {"inherited": KERNEL, "kernel_sha256": KERNEL_SHA,
                                                  "vmlinux_sha256": VMLINUX_SHA},
        }
        manifest.update(package_initramfs(folder/ARCHIVE, args.gzip_initramfs))
        manifest["output"] = str(target)
        manifest_path = folder/"image-result.json"
        manifest_path.write_text(json.dumps(manifest, indent=2)+"\n")
        if RENDERER in replacements:
            card_record["pc_sensor_parent_observer"] = {
                field: card_record.pop(field) for field in ("observer_sha256", "observer_profile", "observer_source_sha256")
            }
            card_record["observer_sha256"] = manifest["pc_observer"]["image_sha256"]
        card_record.update(image=args.number, image_result_sha256=sha(manifest_path))
        (folder/"virtual-card-build.json").write_text(json.dumps(card_record, indent=2)+"\n")
        shutil.copy2(source/"device-checks.json", folder/"device-checks.json")
        if not args.check_only:
            publish(folder, target)
        print(json.dumps({"output": str(target), "published": not args.check_only, "base": args.base,
                          "base_archive_sha256": pins["archive"], "base_observer_sha256": original_observer,
                          "archive_sha256": manifest["archive_sha256"], "baseline_entries": len(old),
                          "archive_compression": manifest["archive_compression"],
                          "archive_bytes": manifest["archive_bytes"],
                          "archive_uncompressed_bytes": manifest["archive_uncompressed_bytes"],
                          "archive_uncompressed_sha256": manifest["archive_uncompressed_sha256"],
                          "guest_files": sorted(payloads)}, indent=2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("number", type=int)
    parser.add_argument("--base", type=int, choices=tuple(BASELINES), default=134, help="Frozen dual-card baseline")
    parser.add_argument("--stage", required=True, type=Path)
    parser.add_argument("--plan", required=True, type=Path)
    parser.add_argument("--kernel", type=Path)
    parser.add_argument("--kernel-sha256")
    parser.add_argument("--vmlinux", type=Path)
    parser.add_argument("--vmlinux-sha256")
    parser.add_argument("--gzip-initramfs", action="store_true",
                        help="Store deterministic gzip-compressed newc at the normal -initrd path")
    parser.add_argument("--check-only", action="store_true", help="Build and verify in a temporary directory only")
    prepare(parser.parse_args())
