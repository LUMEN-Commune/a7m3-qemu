"""Stage an isolated lab build and collect its artifacts without launching QEMU."""

import argparse
import difflib
import hashlib
import json
from pathlib import Path
import secrets
import shutil
import subprocess
import sys

from observer_patch import patch_source, patch_viewer


HERE = Path(__file__).resolve().parent
WORK = HERE.parent
CODEX = Path(r"/path/to/Codex")
LAB = Path(r"/path/to/lab")
PRIVATE = LAB / "project/work/a7-emulator-native-path-v1-build"
TARGET = LAB / "project/work/a7-emulator-native-path-v1"
BACKEND = CODEX / "2026-11-25/zhi/work/menu-pc/test-backend"
SOURCE = BACKEND / "preview-compositor-01"
STOCK = CODEX / "2026-11-17/a/work/ilce-dual/404/firmware.tar_unpacked/0700_part_image/dev/nflasha15_unpacked/lib"
MANIFEST = WORK / "full-runtime-loader-v2/out"
PINS = {
    "libObj.so": (
        "1117453a969c9dedeb9bf6b006514fd9c2644a79085590a797189df109d64d23",
        "bc2e4355a4900edb5a075155f047f5e34e99b8b51de8963c7b417c77fd9269c3",
    ),
    "viewUnified2.so": (
        "f561a1e5fa0d10d55727dd4a10ced97c9613b698a40b489ff9317634485e5129",
        "77019c642c3cc10d702962b9ff42a25a213fc607d60139346d69868bae5a4c9a",
    ),
    "viewUnified4.so": (
        "5dba5a3e036e40b7d852af47cef917ee2a5b11bc100b901ff51207e527b32667",
        "e6286051b09ff9fd84e7f13be33f281c8251cb95fb706f410e2038dc5957088a",
    ),
    "viewUnified6.so": (
        "3f2e9ce62815b1673269691d9239f11f28f9230e60ae7451ad2131b15be22dbc",
        "61599792785b619c55af7c9f2d75e7aabbe904b01a347e3308346a2d80bd98a2",
    ),
}
COMPONENT_PINS = (
    "1e8edb0f80c4d32713450b446e1841b1fabd816aed5d74d43756b41e455050c8",
    "7277457b2fabaf898f950d89653d4ff6a046bf292a70ad640990024f213902a2",
    "7cac92c05d6ca99e14dd02d65c1842e0bba89e9f188aa107dfbb886b25911b7f",
    "8ade182101cf8868804cc644c0878a6d22596a6e54ea6592c8600c6a56e4358d",
)
ARCHIVED_COMPONENTS = {
    "libmenu_receiver404.so": (
        2, "0059273c0113dfdb1a87dfb2c3fe0e2a95db81b643359dacc5b11ac3e9b77e4a",
    ),
    "liba7m3_fn_quick404.so": (
        3, "8008088a4f4f971792f2010dae5f503eca47e0759b28def45a9d381b307b2b66",
    ),
}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def write_text(path, text):
    path.write_text(text, encoding="utf-8", newline="\n")


def stage_assets():
    sys.path.insert(0, str(MANIFEST.parent))
    from report import Assets

    assets = Assets(MANIFEST)
    expected_template = "6564ab07acd85796d444a7a5499ac64abda2710ddad72ec4a721ada2ffa76422"
    if sha(assets.template) != expected_template or tuple(map(sha, assets.component_bytes)) != COMPONENT_PINS:
        raise ValueError("Carrier or embedded component fingerprint differs")
    nonce = secrets.token_bytes(16)
    configured = assets.build_payload(nonce, "install")
    offset = assets.manifest["config_offset"]
    if configured[:offset] != assets.template[:offset] or configured[offset + 104:] != assets.template[offset + 104:]:
        raise ValueError("Carrier input changed outside the documented config")
    plan = {"carrier": {"template_sha256": expected_template, "configured_sha256": sha(configured),
                        "config_offset": offset, "config_bytes": 104, "install_nonce": nonce.hex(),
                        "components": assets.manifest["components"]}, "members": {}}
    for name, (expected, previous) in PINS.items():
        payload = (STOCK / name).read_bytes()
        if sha(payload) != expected:
            raise ValueError(f"Original 4.04 SHA differs: {name}")
        (PRIVATE / name).write_bytes(payload)
        plan["members"]["usr/lib/" + name] = {
            "source": name, "sha256": expected, "old_sha256": previous,
        }
    for name, (index, previous) in ARCHIVED_COMPONENTS.items():
        (PRIVATE / name).write_bytes(assets.component_bytes[index])
        plan["members"]["usr/lib/" + name] = {
            "source": name, "sha256": COMPONENT_PINS[index], "old_sha256": previous,
        }
    carrier_name = "liba7_pc_native_carrier.so"
    (PRIVATE / carrier_name).write_bytes(configured)
    plan["members"]["usr/lib/" + carrier_name] = {"source": carrier_name, "sha256": sha(configured)}
    return plan


def stage_source(plan, evidence):
    def ignore(directory, names):
        return [name for name in names if Path(name).suffix not in ("", ".h", ".c")]

    pristine = PRIVATE / "pristine-observer"
    observer = PRIVATE / "observer"
    shutil.copytree(SOURCE, pristine, ignore=ignore)
    shutil.copytree(pristine, observer)
    for name in ("a7native_abi.h", "native_detail_input.h"):
        shutil.copyfile(WORK / "native-pointer-runtime-v8" / name, observer / name)
    shutil.copyfile(HERE / "pc-native-runtime.h", observer / "pc-native-runtime.h")
    write_text(observer / "pc-carrier-identity.h",
               '#define A7_PC_INSTALL_NONCE "' + plan["carrier"]["install_nonce"] + '"\n')
    patch_source(observer)
    original_viewer = (BACKEND / "native_viewer_backend.py").read_text(encoding="utf-8")
    write_text(PRIVATE / "viewer.py", patch_viewer(original_viewer))
    shutil.copyfile(BACKEND / "camera_test_backend.py", PRIVATE / "camera_test_backend.py")
    shutil.copyfile(HERE / "build_guest.py", PRIVATE / "build_guest.py")
    files = ("ui-observe.c", "ui-input-command.h", "ui-touch-instrument.h")
    diff = []
    for name in files:
        original = (pristine / name).read_text(encoding="utf-8").splitlines(keepends=True)
        changed = (observer / name).read_text(encoding="utf-8").splitlines(keepends=True)
        diff.extend(difflib.unified_diff(original, changed, fromfile=f"a/{name}", tofile=f"b/{name}"))
    diff.extend(difflib.unified_diff(original_viewer.splitlines(keepends=True),
                                   (PRIVATE / "viewer.py").read_text(encoding="utf-8").splitlines(keepends=True),
                                   fromfile="a/native_viewer_backend.py", tofile="b/viewer.py"))
    write_text(evidence / "source.diff", "".join(diff))


def main():
    global PRIVATE, TARGET
    parser = argparse.ArgumentParser()
    parser.add_argument("--retry", action="store_true")
    args = parser.parse_args()
    evidence = HERE
    linux_build = "/project/work/a7-emulator-native-path-v1-build"
    if args.retry:
        linux_build = "/project/work/a7-emulator-native-path-v1-retry-build"
        PRIVATE = LAB / linux_build.lstrip("/")
        TARGET = LAB / "project/work/a7-emulator-native-path-v1-retry"
        evidence = HERE / "retry"
        evidence.mkdir()
    if PRIVATE.exists() or TARGET.exists():
        raise FileExistsError("A private build or published image already exists")
    PRIVATE.mkdir()
    plan = stage_assets()
    write_text(PRIVATE / "build-plan.json", json.dumps(plan, indent=2) + "\n")
    stage_source(plan, evidence)
    prefix = ["wsl.exe", "-d", "YOUR_WSL_DISTRO", "--", "/usr/sbin/chroot",
              "/path/to/lab", "/usr/bin/python3"]
    with (evidence / "build.log").open("x", encoding="utf-8") as log:
        log.write("Host Python: " + sys.executable + "\n")
        log.flush()
        command = prefix + ["-B", linux_build + "/build_guest.py"]
        if args.retry:
            command.append("--retry")
        subprocess.run(command, check=True, stdout=log, stderr=subprocess.STDOUT, text=True)
    for name in ("build-proof.json", "image-result.json", "start-test-backend.sh"):
        shutil.copyfile(TARGET / name, evidence / name)
    print((evidence / "build-proof.json").read_text(encoding="utf-8"), end="")


if __name__ == "__main__":
    main()
