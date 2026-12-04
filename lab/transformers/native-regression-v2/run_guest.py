"""Bounded Linux supervisor for the one private viewer in this directory."""
import json
from pathlib import Path
import subprocess
import time

HERE=Path(__file__).resolve().parent
manifest=json.loads((HERE/"image-result.json").read_text())
if manifest["output"]!=str(HERE):raise RuntimeError("Private image path differs")
session_file=HERE/"native-viewer-session.json"
if session_file.exists():raise FileExistsError("This private fixture already ran")
with (HERE/"viewer-console.log").open("x") as log:
    viewer=subprocess.Popen(["/usr/bin/python3","-B",str(HERE/"viewer.py"),"--commands-only"],
                            stdin=subprocess.DEVNULL,stdout=log,stderr=subprocess.STDOUT)
    started={"viewer_pid":viewer.pid,"monotonic":time.monotonic(),"limit_seconds":7200,
             "archive_sha256":manifest["archive_sha256"]}
    (HERE/"supervisor-start.json").write_text(json.dumps(started,indent=2)+"\n")
    try:
        result=viewer.wait(timeout=7200)
    except subprocess.TimeoutExpired:
        session=json.loads(session_file.read_text())
        run=Path(session["output"])
        live=json.loads((run/"image-result.json").read_text())
        if live["archive_sha256"]!=manifest["archive_sha256"] or live["output"]!=str(HERE):
            raise RuntimeError("Cannot identify private guest for bounded close")
        with (run/"commands.jsonl").open("a") as stream:
            stream.write(json.dumps({"command":"quit","source":"bounded-regression-supervisor"})+"\n")
        result=viewer.wait(timeout=45)
    (HERE/"supervisor-complete.json").write_text(json.dumps({**started,"returncode":result,
        "finished_monotonic":time.monotonic()},indent=2)+"\n")
    if result:raise RuntimeError("Private viewer failed: "+str(result))
