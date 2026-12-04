"""Launch the independently staged native-path emulator through the Windows resolver."""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess


HERE = Path(__file__).resolve().parent
LINUX_TARGET = "/project/work/a7-emulator-native-path-v1"
LAB = Path(r"/path/to/lab")


def sha(path):
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--retry", action="store_true")
    args = parser.parse_args()
    evidence = HERE / "retry" if args.retry else HERE
    linux_target = LINUX_TARGET + "-retry" if args.retry else LINUX_TARGET
    proof = json.loads((evidence / "build-proof.json").read_text(encoding="utf-8"))
    manifest = json.loads((evidence / "image-result.json").read_text(encoding="utf-8"))
    target = LAB / linux_target.lstrip("/")
    paths = (("capture-id-test.cpio", "archive_sha256"),
             ("image-result.json", "manifest_sha256"),
             ("start-test-backend.sh", "launcher_sha256"))
    if manifest["output"] != linux_target or any(sha(target / filename) != proof[key] for filename, key in paths):
        raise RuntimeError("Exact private image proof differs from staged content")
    if (target / "native-viewer-session.json").exists():
        raise RuntimeError("This one-shot fixture already has a session record")
    command = ["wsl.exe", "-d", "YOUR_WSL_DISTRO", "--", "/usr/sbin/chroot",
               "/path/to/lab", "/usr/bin/python3", "-B",
               linux_target + "/viewer.py", "--commands-only"]
    with subprocess.Popen(command) as viewer:
        try:
            code = viewer.wait(timeout=7200)
        except subprocess.TimeoutExpired:
            session = json.loads((target / "native-viewer-session.json").read_text(encoding="utf-8"))
            output = LAB / session["output"].lstrip("/")
            run_manifest = json.loads((output / "image-result.json").read_text(encoding="utf-8"))
            if run_manifest["output"] != linux_target or run_manifest["archive_sha256"] != proof["archive_sha256"]:
                raise RuntimeError("Private run could not be confirmed for bounded close")
            with (output / "commands.jsonl").open("a", encoding="utf-8") as stream:
                stream.write(json.dumps({"command": "quit", "source": "native-path-time-limit"}) + "\n")
            code = viewer.wait(timeout=45)
        if code:
            raise subprocess.CalledProcessError(code, command)


if __name__ == "__main__":
    main()
