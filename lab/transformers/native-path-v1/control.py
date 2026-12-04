"""Normal UART UI controls for the one private native-path emulator run."""

import argparse
import json
from pathlib import Path
import re
import time
import uuid


HERE = Path(__file__).resolve().parent
DISTRO = Path(r"//wsl.localhost/YOUR_WSL_DISTRO")
LAB = DISTRO / "opt/a7-menu-pc-noble-20261129"
TARGET = "/project/work/a7-emulator-native-path-v1"
SESSION = LAB / TARGET.lstrip("/") / "native-viewer-session.json"
EXPECTED_PID = 1535483
EXPECTED_RUN = "/project/output/20261203-115811"
EXPECTED_ARCHIVE = "330dd06df753601d64edd5b293d9934fd211139d6c42587041c4ec5d38305739"
COMMAND = re.compile(
    r"menu|fn|back|enter|status|native-(?:install|status)|disp|quit|nav[789a]|"
    r"(?:dial[12]|wheel2?)[+-]|mode-(?:auto|p|s|a|m|movie|scn|status)|"
    r"tap(?: \d{1,3}){2}|drag(?: \d{1,3}){4}"
)


def configure_retry(pin=False):
    global HERE, TARGET, SESSION, EXPECTED_PID, EXPECTED_RUN, EXPECTED_ARCHIVE
    HERE = HERE / "retry"
    TARGET += "-retry"
    SESSION = LAB / TARGET.lstrip("/") / "native-viewer-session.json"
    proof = json.loads((HERE / "build-proof.json").read_text(encoding="utf-8"))
    EXPECTED_ARCHIVE = proof["archive_sha256"]
    pinned = HERE / "session-pin.json"
    if pin:
        live = json.loads(SESSION.read_text(encoding="utf-8"))
        if live["state"] != "visible" or not re.fullmatch(r"/project/output/\d{8}-\d{6}", live["output"]):
            raise RuntimeError("Exact retry viewer must be visible")
        selected = LAB / live["output"].lstrip("/")
        cmdline = (DISTRO / "proc" / str(live["qemu_pid"]) / "cmdline").read_bytes().split(b"\0")
        manifest = json.loads((selected / "image-result.json").read_text(encoding="utf-8"))
        if ((TARGET + "/capture-id-test.cpio").encode() not in cmdline or
                manifest["output"] != TARGET or manifest["archive_sha256"] != EXPECTED_ARCHIVE):
            raise RuntimeError("Exact retry process and archive differ")
        with pinned.open("x", encoding="utf-8") as stream:
            json.dump({"qemu_pid": live["qemu_pid"], "run": live["output"],
                       "archive_sha256": EXPECTED_ARCHIVE}, stream, indent=2)
    identity = json.loads(pinned.read_text(encoding="utf-8"))
    if identity["archive_sha256"] != EXPECTED_ARCHIVE:
        raise RuntimeError("Retry pin and manifest archive differ")
    EXPECTED_PID, EXPECTED_RUN = identity["qemu_pid"], identity["run"]
    return identity


def bound_session():
    current = json.loads(SESSION.read_text(encoding="utf-8"))
    if (current["qemu_pid"], current["output"]) != (EXPECTED_PID, EXPECTED_RUN):
        raise RuntimeError("Private viewer identity differs")
    return current


def latest_frame(run):
    return max((path for path in run.glob("viewer-*.png")
                if re.fullmatch(r"viewer-\d{4,}\.png", path.name) and path.with_suffix(".json").is_file()),
               key=lambda path: int(path.stem.removeprefix("viewer-")), default=None)


def send(command):
    if not COMMAND.fullmatch(command):
        raise ValueError("Expected a supported normal PC control")
    if command.startswith(("tap ", "drag ")):
        if not all(number < limit for number, limit in
                   zip(map(int, command.split()[1:]), (640, 480, 640, 480))):
            raise ValueError("Gesture exceeds the guest display bounds")
    if bound_session()["state"] != "visible":
        raise RuntimeError("Exact viewer is not ready")
    process = DISTRO / "proc" / str(EXPECTED_PID)
    cmdline = (process / "cmdline").read_bytes().split(b"\0")
    run = LAB / EXPECTED_RUN.lstrip("/")
    manifest = json.loads((run / "image-result.json").read_text(encoding="utf-8"))
    if ((TARGET + "/capture-id-test.cpio").encode() not in cmdline or
            manifest["output"] != TARGET or manifest["archive_sha256"] != EXPECTED_ARCHIVE):
        raise RuntimeError("Private QEMU archive identity differs")

    source = "native-path-v1-" + uuid.uuid4().hex
    before = latest_frame(run)
    serial = run / "serial.log"
    ack_file = run / "native-viewer-input.jsonl"
    start = serial.stat().st_size
    ack_start = ack_file.stat().st_size if ack_file.is_file() else 0
    with (run / "commands.jsonl").open("a", encoding="utf-8") as stream:
        stream.write(json.dumps({"command": command, "source": source}) + "\n")
    began = time.monotonic()
    deadline = began + (100 if command == "native-install" else 40)
    ack = None
    while time.monotonic() <= deadline:
        time.sleep(0.25)
        try:
            now = bound_session()
        except json.JSONDecodeError:
            continue
        if command == "quit":
            if now["state"] == "closed" and not process.exists():
                return {"command": command, "closed": True, "run": EXPECTED_RUN}
            continue
        if now["state"] != "visible":
            raise RuntimeError(f"Viewer changed state during {command}: {now}")
        if ack is None and ack_file.is_file():
            with ack_file.open("rb") as stream:
                stream.seek(ack_start)
                for line in stream.read().split(b"\n")[:-1]:
                    row = json.loads(line)
                    if row["source"] == source and row["command"] == command:
                        ack = row
        if not ack or time.monotonic() - began < 1.4:
            continue
        with serial.open("rb") as stream:
            stream.seek(start)
            trace = stream.read()
        if command == "native-install":
            markers = (b"pc.native.report.records=", b"pc.native.report.truncated=", b"pc.native.report.limit=",
                       b"UI_A7_NATIVE_LOAD_ERROR", b"pc.native.install.directory.error=",
                       b"pc.native.install.already_attempted=", b"pc.native.report.open.error=",
                       b"pc.native.report.serial.error=", b"pc.native.install.stock_not_warmed=")
            if not any(marker in trace for marker in markers):
                continue
        elif command == "native-status":
            if b"UI_A7_NATIVE_PATH " not in trace and b"pc.native.status.resident.absent=" not in trace:
                continue
        frame = latest_frame(run)
        if frame is None or frame == before:
            continue
        metadata = json.loads(frame.with_suffix(".json").read_text(encoding="utf-8"))
        result = {
            "command": command, "source": source, "run": EXPECTED_RUN, "qemu_pid": EXPECTED_PID,
            "ack": ack, "frame": str(frame), "native_frame": metadata["frame"],
            "image_sha256": EXPECTED_ARCHIVE, "fresh_native_presentation": metadata.get("fresh_native_presentation"),
            "serial_start": start, "serial_end": start + len(trace),
        }
        (HERE / "steps").mkdir(exist_ok=True)
        (HERE / "steps" / (source + ".log")).write_bytes(trace)
        with (HERE / "steps.jsonl").open("a", encoding="utf-8") as stream:
            stream.write(json.dumps(result) + "\n")
        return result
    raise TimeoutError(f"Missing acknowledged evidence for {command!r}; gesture was not replayed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("command", nargs="?")
    parser.add_argument("--retry", action="store_true")
    parser.add_argument("--pin-session", action="store_true")
    arguments = parser.parse_args()
    if arguments.retry:
        identity = configure_retry(arguments.pin_session)
    if arguments.pin_session and arguments.retry and arguments.command is None:
        print(json.dumps(identity, indent=2))
    elif arguments.command:
        print(json.dumps(send(arguments.command), indent=2))
    else:
        parser.error("Provide a command or pin the retry session")
