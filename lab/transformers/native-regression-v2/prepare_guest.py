"""Stage an independent original-queue PC guest for one frozen candidate case."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import secrets
import shutil
import subprocess
import sys

HERE=Path(__file__).resolve().parent
WORK=HERE.parent
sys.path.insert(0,str(WORK/"emulator-native-path-v1"))
import prepare_host as base
from observer_patch import change
sys.path.insert(0,str(WORK/"full-runtime-loader-v2"))
from report import Assets

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def write(path,value):path.write_text(value,encoding="utf-8",newline="\n")

def main():
    p=argparse.ArgumentParser();p.add_argument("--case",required=True);args=p.parse_args()
    if not re.fullmatch(r"[a-z0-9-]{1,48}",args.case):raise ValueError("Invalid case")
    case=HERE/args.case
    proof=json.loads((case/"carrier-proof.json").read_text())
    assets=Assets(case/"carrier/out")
    if sha(case/"carrier/out/full-runtime.json")!=proof["manifest_sha256"]:
        raise ValueError("Carrier manifest changed")
    if not assets.manifest["fixture"] or assets.manifest["scope"]!=proof["scope"]:
        raise ValueError("Expected explicit PC-only candidate")
    linux_target="/project/work/a7-native-regression-"+args.case
    linux_build=linux_target+"-build"
    base.PRIVATE=base.LAB/linux_build.lstrip("/")
    base.TARGET=base.LAB/linux_target.lstrip("/")
    if base.PRIVATE.exists() or base.TARGET.exists():raise FileExistsError("Isolated target already exists")
    base.PRIVATE.mkdir()
    nonce=secrets.token_bytes(16)
    configured=assets.build_payload(nonce,"install")
    plan={"carrier":{"template_sha256":assets.manifest["template_sha256"],
          "configured_sha256":hashlib.sha256(configured).hexdigest(),
          "config_offset":assets.manifest["config_offset"],"config_bytes":104,
          "install_nonce":nonce.hex(),"components":assets.manifest["components"],
          "scope":proof["scope"]},"members":{}}
    for name,(expected,previous) in base.PINS.items():
        source=base.STOCK/name
        if sha(source)!=expected:raise ValueError("Stock file changed: "+name)
        shutil.copyfile(source,base.PRIVATE/name)
        plan["members"]["usr/lib/"+name]={"source":name,"sha256":expected,"old_sha256":previous}
    for name,(index,previous) in base.ARCHIVED_COMPONENTS.items():
        raw=assets.component_bytes[index];(base.PRIVATE/name).write_bytes(raw)
        plan["members"]["usr/lib/"+name]={"source":name,"sha256":hashlib.sha256(raw).hexdigest(),"old_sha256":previous}
    carrier="liba7_pc_native_carrier.so";(base.PRIVATE/carrier).write_bytes(configured)
    plan["members"]["usr/lib/"+carrier]={"source":carrier,"sha256":hashlib.sha256(configured).hexdigest()}
    write(base.PRIVATE/"build-plan.json",json.dumps(plan,indent=2)+"\n")
    base.stage_source(plan,case)
    observer=base.PRIVATE/"observer"
    for name in ("telemetry_v9.h","menu_refresh_bridge.h","owner_binding.h","detail_poll_bridge.h",
                 "menu_receiver_status.h","fnq_receiver_status.h"):
        shutil.copyfile(WORK/"native-pointer-runtime-v9"/name,observer/name)
    shutil.copyfile(HERE/"pc-telemetry.h",observer/"pc-telemetry.h")
    runtime_source=WORK/assets.manifest["native_candidate"]
    trace_define=""
    if (runtime_source/"fntrace_v10.h").is_file():
        shutil.copyfile(runtime_source/"fntrace_v10.h",observer/"fntrace_v10.h")
        trace_define="#define A7_PC_FNTRACE_V10 1\n"
    write(observer/"pc-native-runtime.h",(observer/"pc-native-runtime.h").read_text()+
          '\n'+trace_define+'#include "pc-telemetry.h"\n')
    command=observer/"ui-input-command.h";text=command.read_text()
    text=change(text,"    UI_COMMAND_NATIVE_INSTALL, UI_COMMAND_NATIVE_STATUS\n",
                "    UI_COMMAND_NATIVE_INSTALL, UI_COMMAND_NATIVE_STATUS, UI_COMMAND_NATIVE_TRACE, UI_COMMAND_NATIVE_WARM\n")
    text=change(text,'    else if (ui_command_literal(command, length, "native-status", 13))\n',
                '    else if (ui_command_literal(command, length, "native-trace", 12))\n'
                '        parsed.kind = UI_COMMAND_NATIVE_TRACE;\n'
                '    else if (ui_command_literal(command, length, "native-status", 13))\n')
    text=change(text,'    else if (ui_command_literal(command, length, "native-trace", 12))\n',
                '    else if (ui_command_literal(command, length, "native-warm", 11))\n'
                '        parsed.kind = UI_COMMAND_NATIVE_WARM;\n'
                '    else if (ui_command_literal(command, length, "native-trace", 12))\n')
    write(command,text)
    touch=observer/"ui-touch-instrument.h";text=touch.read_text()
    text=change(text,"                            command->kind != UI_COMMAND_NATIVE_STATUS))",
                "                            command->kind != UI_COMMAND_NATIVE_STATUS &&\n"
                "                            command->kind != UI_COMMAND_NATIVE_TRACE &&\n"
                "                            command->kind != UI_COMMAND_NATIVE_WARM))")
    text=change(text,"        if (command.kind == UI_COMMAND_NATIVE_STATUS) {\n",
                "        if (command.kind == UI_COMMAND_NATIVE_TRACE) {\n"
                "            pc_native_trace();\n            continue;\n        }\n"
                "        if (command.kind == UI_COMMAND_NATIVE_STATUS) {\n")
    text=change(text,"        if (command.kind == UI_COMMAND_NATIVE_TRACE) {\n",
                "        if (command.kind == UI_COMMAND_NATIVE_WARM) {\n"
                "            pc_native_warm_stock();\n            continue;\n        }\n"
                "        if (command.kind == UI_COMMAND_NATIVE_TRACE) {\n")
    write(touch,text)
    mainfile=observer/"ui-observe.c";text=mainfile.read_text()
    text=change(text,"action==UI_COMMAND_NATIVE_INSTALL || action==UI_COMMAND_NATIVE_STATUS) {",
                "action==UI_COMMAND_NATIVE_INSTALL || action==UI_COMMAND_NATIVE_STATUS ||\n"
                "            action==UI_COMMAND_NATIVE_TRACE || action==UI_COMMAND_NATIVE_WARM) {")
    write(mainfile,text)
    viewer=base.PRIVATE/"viewer.py"
    write(viewer,change(viewer.read_text(),"native-(?:install|status)","native-(?:install|status|trace|warm)"))
    builder=base.PRIVATE/"build_guest.py"
    write(builder,change(builder.read_text(),'TARGET = WORK / "a7-emulator-native-path-v1"',
                         'TARGET = WORK / "a7-native-regression-'+args.case+'"'))
    with (case/"build.log").open("x",encoding="utf-8") as log:
        subprocess.run(["wsl.exe","-d","YOUR_WSL_DISTRO","--","/usr/sbin/chroot",
                       "/path/to/lab","/usr/bin/python3","-B",
                       linux_build+"/build_guest.py"],stdout=log,stderr=subprocess.STDOUT,check=True)
    for name in ("build-proof.json","image-result.json","start-test-backend.sh"):
        shutil.copyfile(base.TARGET/name,case/name)
    config={"case":args.case,"target":linux_target,"source":linux_build,
            "archive_sha256":json.loads((case/"build-proof.json").read_text())["archive_sha256"],
            "carrier_manifest":str(assets.directory/"full-runtime.json"),"scope":proof["scope"],
            "stock_warmup":"Explicit PC-only native-warm dlopen of exact original libraries; all inputs remain native queue"}
    write(case/"case.json",json.dumps(config,indent=2)+"\n")
    print(json.dumps(config,indent=2))

if __name__=="__main__":main()
