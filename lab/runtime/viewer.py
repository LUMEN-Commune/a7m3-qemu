"""Native QEMU frames and UART controls for the Windows test viewer."""
from pathlib import Path
import argparse,hashlib,json,os,queue,re,sys,threading,time
from camera_test_backend import Camera
p=argparse.ArgumentParser()
p.add_argument('--diagnostic-hold',action='store_true')
p.add_argument('--image',type=int)
p.add_argument('--commands-only',action='store_true',help='Use the per-run command file for unattended tests')
args=p.parse_args()
closing=threading.Event();pending=queue.Queue();output_lock=threading.Lock();uart_lock=threading.Lock()
D=Path(__file__).resolve().parent
session={'scope':'PC synthetic backends, original native framebuffer; no camera transport','state':'starting'}
camera=None
def emit(kind,**values):
    with output_lock:print('A7_VIEWER '+json.dumps(dict(kind=kind,**values)),flush=True)
def save(): (D/'native-viewer-session.json').write_text(json.dumps(session,indent=2)+'\n')
def before_snapshot_stop():
    """Do not let a QMP screenshot stop terminate the active GDB observation."""
    deadline=time.monotonic()+370
    reported=False
    while not closing.is_set():
        try: trace=json.loads((D/'native-touch-trace-session.json').read_text())
        except FileNotFoundError:return
        except json.JSONDecodeError:
            time.sleep(.05);continue
        if trace.get('run')!=str(camera.output) or trace.get('state') not in ('starting','armed'):
            return
        pid=trace.get('gdb_pid')
        if pid:
            try:os.kill(pid,0)
            except ProcessLookupError:return
        if not reported:
            emit('status',message='Native trace active; frame capture queued')
            reported=True
        if time.monotonic()>=deadline:
            raise TimeoutError('Trace did not release QMP snapshot boundary within 370 seconds')
        time.sleep(.1)
    raise InterruptedError('camera window closed while waiting for native trace')
def dispatch_message(message):
    command=message['command']
    if command=='quit':closing.set();pending.put(None);return
    if not re.fullmatch(r'(menu|fn|enter|back|disp|snapshot|status|native-(?:install|status|trace|warm)|nav[789a]|(?:dial[12]|wheel2?)[+-]|mode-(?:auto|p|s|a|m|movie|scn|status)|pointer-(?:on|off)|tap \d{1,3} \d{1,3}|drag \d{1,3} \d{1,3} \d{1,3} \d{1,3})',command):
        raise ValueError('Unsupported viewer input')
    if command.startswith('pointer-') and (build_manifest.get('menu_candidate') is not None or
            build_manifest.get('pc_observer',{}).get('override')!='/delivery/test-backend/stock-menu-capability-01/libuiobserve.so'):
        raise ValueError('Mode-only experiment requires the explicit stock-menu PC image')
    if camera is None or session['state']!='visible':raise RuntimeError('Guest not ready')
    with uart_lock:
        camera.rawUART(command)
        with (camera.output/'native-viewer-input.jsonl').open('a') as stream:
            stream.write(json.dumps({'monotonic':time.monotonic(),'command':command,'source':message.get('source','windows-viewer')})+'\n')
    pending.put(command)

def reader():
    try:
        for line in sys.stdin:
            dispatch_message(json.loads(line))
            if closing.is_set():return
    except Exception as error:emit('error',message=repr(error))
    finally:closing.set();pending.put(None)

def external_reader():
    """The same PC UART test API without occupying Windows mouse input."""
    seen=0
    try:
        while not closing.wait(.1):
            rows=(camera.output/'commands.jsonl').read_text().split('\n')[:-1]
            for line in rows[seen:]:
                dispatch_message(json.loads(line))
                if closing.is_set():return
            seen=len(rows)
    except Exception as error:
        emit('error',message='PC command channel: '+repr(error));closing.set();pending.put(None)

try:
    build_dir = D if args.image is None else Path('/project/work') / f'capture-id-test-{args.image}'
    build_manifest=json.loads((build_dir/'image-result.json').read_text())
    launcher = build_dir / 'start-test-backend.sh'
    if args.image is not None:
        archive = build_dir / 'capture-id-test.cpio'
        if build_manifest['output'] != str(build_dir) or f' -initrd {archive} ' not in launcher.read_text():
            raise ValueError('Archived launch configuration differs from the requested image')
        with archive.open('rb') as stream:
            if hashlib.file_digest(stream,'sha256').hexdigest() != build_manifest['archive_sha256']:
                raise ValueError('Archived image hash differs')
    observer=build_dir/'rootfs/usr/lib/libuiobserve.so'
    wheel_input=False
    if observer.is_file():
        binary=observer.read_bytes()
        wheel_input=(hashlib.sha256(binary).hexdigest()==build_manifest.get('pc_observer',{}).get('image_sha256')
                     and all(command in binary for command in (b'wheel+\x00',b'wheel-\x00')))
    started=time.monotonic()
    camera=Camera(closing,gdb=True,launcher=launcher)
    (camera.output/'image-result.json').write_text(json.dumps(build_manifest,indent=2)+'\n')
    session['kernel_vmlinux']=build_manifest.get('pc_kernel_vmlinux','/project/work/kbuild-ui/vmlinux')
    camera.before_snapshot_stop=before_snapshot_stop
    session.update(output=str(camera.output),gdb_endpoint=str(camera.gdb_endpoint),qemu_pid=camera.process.pid)
    save()
    camera.snapshot('viewer-initial',timeout=180)
    if build_manifest.get('virtual_sd_cards'):
        expected = {item['path']:item['bytes'] for item in build_manifest['virtual_sd_cards'].values()}
        attached = camera.call('query-block')
        actual = {d['inserted']['image']['filename']:d['inserted']['image']['virtual-size']
                  for d in attached if 'inserted' in d and not d['inserted']['ro']}
        if actual != expected:
            raise RuntimeError('Dual SD attachment differs from the image manifest')
        serial = (camera.output/'serial.log').read_bytes()
        if not all(marker in serial for marker in (b'A7M3_PC_DUAL_SD_READY', b'A7M3_PC_SD_FAT_READ_OK slot=1', b'A7M3_PC_SD_FAT_READ_OK slot=2')):
            raise RuntimeError('Guest did not verify both SD partitions')
        (camera.output/'dual-card-attachments.json').write_text(json.dumps(attached,indent=2)+'\n')
    if build_manifest.get('virtual_sd_card'):
        emit('status',message='Starting the virtual memory card...')
        while time.monotonic()-started<45:time.sleep(.1)
        camera.rawUART('snapshot')
        camera.snapshot('viewer-initial',timeout=3,allow_unchanged=True)
    (camera.output/'commands.jsonl').touch(exist_ok=False)
    session['state']='visible';save()
    emit('frame',run=camera.output.name,name='viewer-initial.png',frame=camera.frame)
    emit('ready',output=str(camera.output),wheel_input=wheel_input)
    if not args.commands_only:
        threading.Thread(target=reader,daemon=True).start()
    threading.Thread(target=external_reader,daemon=True).start()
    camera.rawUART('status')
    capture_count=0;refresh_until=0.0
    while not closing.is_set():
        try:
            command=pending.get(timeout=1.0)
            refresh_until=time.monotonic()+8.0
        except queue.Empty:
            if time.monotonic()>=refresh_until:continue
            command='snapshot'
        if command is None:break
        time.sleep(.2)
        while not pending.empty():
            if pending.get_nowait() is None:closing.set()
        if closing.is_set():break
        capture_count+=1
        name=f'viewer-{capture_count:04d}'
        with uart_lock:camera.rawUART('snapshot')
        try:
            camera.snapshot(name,timeout=3,allow_unchanged=True)
        except RuntimeError as error:
            if str(error) != 'native frame changed after publication':
                raise
            # Capture again through the normal refresh loop. Never replay the
            # user's input or publish an image whose pixel hash did not match.
            emit('status',message='Waiting for the next verified camera frame')
            continue
        emit('frame',run=camera.output.name,name=name+'.png',frame=camera.frame)
        with uart_lock:camera.rawUART('status')
except Exception as error:
    session['error']=repr(error);emit('error',message=repr(error))
    if (args.diagnostic_hold and camera is not None
        and 'DMP.fill.UNSUPPORTED' in str(error) and not closing.is_set()):
        # Explicit diagnostic mode: retain the actual failed guest for read-only
        # inspection. Never publish a frame or treat this as a rendering pass.
        session['state']='diagnostic';save()
        emit('status',message='Render failed; guest retained for diagnosis (no valid frame)')
        camera.rawUART('status')
        threading.Thread(target=reader,daemon=True).start()
        while not closing.is_set():closing.wait(.2)
finally:
    try:
        if camera is not None:camera.close()
    except Exception as error:session['close_error']=repr(error)
    session['state']='closed';save();emit('closed')
