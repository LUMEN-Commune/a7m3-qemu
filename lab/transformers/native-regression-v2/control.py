"""Normal commands to one pinned candidate PC instance; no direct UI bypass."""
import argparse
import importlib.util
import json
from pathlib import Path
import re
import sys

HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location("native_path_control_v1",HERE.parent/"emulator-native-path-v1/control.py")
original=importlib.util.module_from_spec(spec)
spec.loader.exec_module(original)
BASE_COMMAND_PATTERN=original.COMMAND.pattern

def configure(case_name,pin=False):
    if not re.fullmatch(r"[a-z0-9-]{1,48}",case_name):raise ValueError("Invalid case")
    case=HERE/case_name;config=json.loads((case/"case.json").read_text())
    original.HERE=case
    original.TARGET=config["target"]
    original.SESSION=original.LAB/config["target"].lstrip("/")/"native-viewer-session.json"
    original.EXPECTED_ARCHIVE=config["archive_sha256"]
    if pin:
        session=json.loads(original.SESSION.read_text())
        if session["state"]!="visible":raise RuntimeError("Viewer is not ready")
        manifest=json.loads((original.LAB/session["output"].lstrip("/")/"image-result.json").read_text())
        if manifest["archive_sha256"]!=config["archive_sha256"] or manifest["output"]!=config["target"]:
            raise RuntimeError("Private image identity differs")
        with (case/"session-pin.json").open("x") as stream:
            json.dump({"pid":session["qemu_pid"],"run":session["output"],
                       "archive_sha256":config["archive_sha256"]},stream,indent=2)
    identity=json.loads((case/"session-pin.json").read_text())
    if identity["archive_sha256"]!=config["archive_sha256"]:raise ValueError("Pin differs")
    original.EXPECTED_PID=identity["pid"];original.EXPECTED_RUN=identity["run"]
    original.COMMAND=re.compile(BASE_COMMAND_PATTERN.replace("install|status","install|status|trace|warm"))
    return original

if __name__=="__main__":
    parser=argparse.ArgumentParser();parser.add_argument("--case",required=True)
    parser.add_argument("--pin",action="store_true");parser.add_argument("command",nargs="?")
    args=parser.parse_args();control=configure(args.case,args.pin)
    if args.command:
        result=control.send(args.command)
        if args.command=="native-trace":
            data=(control.HERE/"steps"/(result["source"]+".log")).read_bytes()
            trace=re.findall(rb"^UI_A7_TELEMETRY_V9 (\{.*\})$",data,re.M)
            if not trace:raise RuntimeError("No telemetry receipt; do not replay automatically")
            result["telemetry"]=json.loads(trace[-1])
        print(json.dumps(result,indent=2))
    else:print(json.dumps(control.bound_session(),indent=2))
