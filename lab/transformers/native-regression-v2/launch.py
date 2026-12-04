"""Start the bounded private viewer with independent logs; does not deploy to camera."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess

HERE=Path(__file__).resolve().parent
LAB=Path(r"/path/to/lab")
def sha(path):
    with path.open("rb") as stream:return hashlib.file_digest(stream,"sha256").hexdigest()

def main():
    parser=argparse.ArgumentParser();parser.add_argument("--case",required=True);args=parser.parse_args()
    if not re.fullmatch(r"[a-z0-9-]{1,48}",args.case):raise ValueError("Invalid case")
    case=HERE/args.case;config=json.loads((case/"case.json").read_text())
    proof=json.loads((case/"build-proof.json").read_text())
    target=LAB/config["target"].lstrip("/")
    for filename,key in (("capture-id-test.cpio","archive_sha256"),
                         ("image-result.json","manifest_sha256"),("start-test-backend.sh","launcher_sha256")):
        if sha(target/filename)!=proof[key]:raise RuntimeError("Private image changed: "+filename)
    if (case/"launch-intent.json").exists() or (target/"native-viewer-session.json").exists():
        raise RuntimeError("One launch already attempted; inspect its state")
    with (case/"launch-intent.json").open("x") as stream:
        json.dump({"case":args.case,"target":config["target"],"archive_sha256":proof["archive_sha256"]},stream)
    shutil.copyfile(HERE/"run_guest.py",target/"run_guest.py")
    script=r'''
import json,subprocess,sys
from pathlib import Path
target=Path(sys.argv[1])
with (target/'supervisor.log').open('x') as log:
    process=subprocess.Popen(['/usr/bin/python3','-B',str(target/'run_guest.py')],
        stdin=subprocess.DEVNULL,stdout=log,stderr=subprocess.STDOUT,start_new_session=True)
print(json.dumps({'supervisor_pid':process.pid,'target':str(target)}))
'''
    proc=subprocess.run(["wsl.exe","-d","YOUR_WSL_DISTRO","--","/usr/sbin/chroot",
                         "/path/to/lab","/usr/bin/python3","-B","-c",script,
                         config["target"]],capture_output=True,check=False)
    (case/"launch.stdout").write_bytes(proc.stdout);(case/"launch.stderr").write_bytes(proc.stderr)
    if proc.returncode:raise RuntimeError("Launch may have started; inspect before retry")
    receipt=json.loads(proc.stdout)
    (case/"launch-receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    print(json.dumps(receipt,indent=2))

if __name__=="__main__":main()
