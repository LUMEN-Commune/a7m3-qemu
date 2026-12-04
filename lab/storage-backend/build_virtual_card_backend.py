"""Reproduce the explicit file-backed PC test image; no physical devices."""
from pathlib import Path
import argparse,json,subprocess,hashlib,re
D=Path('/delivery/test-backend')
p=argparse.ArgumentParser();p.add_argument('--image',type=int,required=True);p.add_argument('--menu-candidate',choices=('candidate-07-modal','candidate-08-gray','candidate-09-popup-swipe','candidate-10-popup-swipe','candidate-11-menus','candidate-12-header','candidate-13-header-model','candidate-14-nav-contract','candidate-15-swipe-leave','candidate-v10-fresh-stock-fnq-r5','candidate-fn-source-port-01','candidate-fn-source-port-20','candidate-fn-source-port-19','candidate-fn-source-port-18','candidate-fn-source-port-17','candidate-fn-source-port-16','candidate-fn-source-port-15','candidate-fn-source-port-14','candidate-fn-source-port-13','candidate-fn-source-port-12','candidate-fn-source-port-11','candidate-fn-source-port-10','candidate-fn-source-port-09','candidate-fn-source-port-08','candidate-fn-source-port-07','candidate-fn-source-port-06','candidate-fn-source-port-05','candidate-fn-source-port-04','candidate-fn-source-port-03','candidate-fn-source-port-02'));p.add_argument('--ee-service',choices=('record-only-no-replies','synthetic-ee-start','synthetic-ee-3036','synthetic-ee-startup'),default='record-only-no-replies');p.add_argument('--stock-menu-probe',action='store_true');p.add_argument('--observer-profile',choices=('baseline','menu-input','menu-native'),default='baseline');p.add_argument('--release-lock-service',choices=('record-only-no-replies','synthetic-release-4049','synthetic-release-4049-spinal-error','synthetic-release-4049-spinal-native'));p.add_argument('--effect-probe',action='store_true');p.add_argument('--effect-service',choices=('synthetic-native-pin-defaults',));p.add_argument('--tcub-getpin',action='store_true');p.add_argument('--pin-connect',action='store_true');p.add_argument('--camera-pin-service',action='store_true')
p.add_argument('--pc-kasha', type=Path, help='Use this KASHA candidate in the isolated PC root filesystem')
p.add_argument('--dual-sd', action='store_true', help='Attach the 1 GiB Slot 1 and 512 MiB Slot 2 media')
p.add_argument('--sd-insertion', choices=('cached','add-slot1','insert-both'), default='cached')
p.add_argument('--slot1-fat16', action='store_true')
a=p.parse_args()
if a.slot1_fat16 and not a.dual_sd:raise ValueError('The Slot 1 FAT16 disk requires dual SD')
if a.sd_insertion != 'cached' and not a.dual_sd:raise ValueError('Media insertion events require two storage devices')
if a.camera_pin_service and not a.pin_connect:raise ValueError('Camera pins require original pin runtime')
if a.pin_connect and not (a.tcub_getpin and a.effect_service):raise ValueError('Pin connect requires both existing owners')
if a.effect_probe and a.effect_service:raise ValueError('One explicit effect queue owner required')
if a.stock_menu_probe and a.menu_candidate:raise ValueError('Stock menu probe excludes custom menu code')
if not 50<=a.image<=999:raise ValueError('Fresh bounded image number required')
out=Path('/project/work')/('capture-id-test-'+str(a.image))
if out.exists():raise FileExistsError(out)
commands=[]
def run(command):
    result=subprocess.run(command,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    commands.append({'command':command,'returncode':result.returncode,'output':result.stdout})
    if result.returncode:raise RuntimeError(result.stdout)
    return result.stdout
cc='/project/work/armv7-eabihf--glibc--stable-2020.08-1/bin/arm-linux-gcc'
flags=['-std=c11','-O2','-Wall','-Wextra','-Werror']
if a.dual_sd:
    run(['cc',*flags,str(D/'check_mcmnd_fixture.c'),'-o','/tmp/a7-dual-mcmnd-check'])
    run(['/tmp/a7-dual-mcmnd-check'])
    run([cc,*flags,str(D/'mcmnd_test_service.c'),'-o',str(D/'mcmnd-test-service'),
         '-ldl','-Wl,--dynamic-linker=/lib/ld-linux.so.3'])
run(['cc',*flags,str(D/'check_capture_id_protocol.c'),'-o','/tmp/a7-capture-id-check'])
run(['/tmp/a7-capture-id-check'])
run([cc,*flags,str(D/'capture_id_service.c'),'-o',str(D/'capture-id-test'),
     '-ldl','-Wl,--dynamic-linker=/lib/ld-linux.so.3'])
for name in ('sd_block','sd_file_io','tcub_format3','ee_fixture','ee3036','ee40cc','ee4000','ee4029','ee4036','ee302a','ee401b','ee4090','ee40f6','ee4067','release4049','release9','spinal404a_error','spinal_native','effect_getpin','tcub_getpin','native_pin_contract'):
    binary='/tmp/a7-main-check-'+name
    run(['cc',*flags,str(D/('check_'+name+'.c')),'-o',binary]);run([binary])
if a.camera_pin_service:
    run(['cc',*flags,str(D/'check_camera_pin_getpin.c'),'-o','/tmp/a7-camera-pin-check']);run(['/tmp/a7-camera-pin-check'])
run(['/usr/bin/python3',str(D/'check_tcub_fixture.py')])
run([cc,*flags,str(D/'tcub_test_service.c'),'-o',str(D/'tcub-test-service'),'-ldl','-Wl,--dynamic-linker=/lib/ld-linux.so.3'])
if a.camera_pin_service:
    run([cc,*flags,str(D/'camera_pin_test_service.c'),'-o',str(D/'camera-pin-test-service'),'-ldl','-Wl,--dynamic-linker=/lib/ld-linux.so.3'])
if a.effect_service:
    run([cc,*flags,str(D/'effect_test_service.c'),'-o',str(D/'effect-test-service'),'-ldl','-Wl,--dynamic-linker=/lib/ld-linux.so.3'])
if a.effect_probe:
    run([cc,*flags,str(D/'effect_request_probe.c'),'-o',str(D/'effect-request-probe'),'-ldl','-Wl,--dynamic-linker=/lib/ld-linux.so.3'])
run([cc,*flags,str(D/'ee_test_service.c'),'-o',str(D/'ee-test-service'),'-ldl','-Wl,--dynamic-linker=/lib/ld-linux.so.3'])
if a.release_lock_service:
    run([cc,*flags,str(D/'release_lock_test_service.c'),'-o',str(D/'release-lock-test-service'),'-ldl','-Wl,--dynamic-linker=/lib/ld-linux.so.3'])
run([cc,*flags,'-shared','-fPIC',str(D/'storage_observe.c'),'-o',str(D/'libpcstorageobserve.so'),'-ldl','-pthread'])
observer_dir='stock-menu-capability-01' if a.stock_menu_probe else 'dmp-virtual-address-01'
if a.observer_profile in ('menu-input','menu-native'):
    if a.stock_menu_probe:raise ValueError('Choose one explicit observer profile')
    observer_dir='menu-input-02' if a.observer_profile=='menu-native' else 'menu-input-01'
    run([cc,*flags,'-shared','-fPIC',str(D/observer_dir/'ui-observe.c'),'-o',str(D/observer_dir/'libuiobserve.so'),'-ldl','-pthread'])
observer_versions=run([cc.replace('gcc','readelf'),'--version-info',str(D/observer_dir/'libuiobserve.so')])
glibc_versions=sorted(set(re.findall(r'Name: GLIBC_(\d+(?:\.\d+)+)',observer_versions)))
if not glibc_versions or any(tuple(map(int,v.split('.')))>(2,11,2) for v in glibc_versions):
    raise ValueError('Observer requires unsupported camera glibc version: '+repr(glibc_versions))
options=['--name',out.name,'--touch-operation','--observer',str(D/observer_dir/'libuiobserve.so'),
 '--vdf-service','10000','--vdf-aspect','00','--upm-boot-words','2,1,1,0,1,0',
 '--native-stack-kib','2048','--mic-query-absent-audio','--vdf-black-frame',
 '--vdf-face-frame','--vdf-focus-pending-frame','--vdf-request-limit','4096',
 '--tcub-regene-format3','--virtual-sd-card','--virtual-sd-slot','a',
 '--storage-observe','--storage-control-fixture','--storage-mount-basic',
 '--storage-card-info','--mcmnd-service','virtual-sd-a','--mcmnd-device-id','0x101',
 '--ee-service',a.ee_service]
if a.release_lock_service:options.extend(['--release-lock-service',a.release_lock_service])
if a.camera_pin_service:options.append('--camera-pin-service')
if a.pin_connect:options.append('--pin-connect')
if a.tcub_getpin:options.append('--tcub-getpin')
if a.effect_probe:options.append('--effect-probe')
if a.effect_service:options.extend(['--effect-service',a.effect_service])
if a.menu_candidate:options.extend(['--menu-candidate',a.menu_candidate])
if a.pc_kasha:options.extend(['--pc-kasha',str(a.pc_kasha)])
if a.dual_sd:options.append('--dual-sd')
if a.dual_sd:options.extend(['--sd-insertion', a.sd_insertion])
if a.slot1_fat16:options.append('--slot1-fat16')
run(['/usr/bin/python3',str(D/'prepare_backend_image.py'),*options])
image_result_path=out/'image-result.json'
image_result=json.loads(image_result_path.read_text())
if bool(image_result.get('virtual_sd_cards')) != a.dual_sd:
    raise ValueError('Prepared image dual-card profile differs')
if a.dual_sd:
    expected={'cached':'dual-sd', 'add-slot1':'dual-sd-hot-insert', 'insert-both':'dual-sd-insert-edge'}[a.sd_insertion]
    if image_result['mcmnd_service'] != expected:
        raise ValueError('Prepared image media insertion sequence differs')
if a.pc_kasha and image_result['pc_shutter_audio']['candidate_sha256'] != hashlib.sha256(a.pc_kasha.read_bytes()).hexdigest():
    raise ValueError('Guest KASHA readback differs')
actual_candidate=image_result.get('menu_candidate')
if (actual_candidate.get('name') if actual_candidate else None)!=a.menu_candidate:
    raise RuntimeError('Prepared image menu-candidate identity differs')
if image_result.get('camera_pin_service')!=a.camera_pin_service:raise RuntimeError('Prepared camera pins differ')
if image_result.get('pin_connect')!=a.pin_connect:raise RuntimeError('Prepared pin-connect differs')
if image_result.get('tcub_getpin')!=a.tcub_getpin:raise RuntimeError('Prepared image TCUB GetPin differs')
if image_result.get('effect_service')!=a.effect_service:raise RuntimeError('Prepared image effect service differs')
if image_result.get('effect_record_only_probe')!=a.effect_probe:raise RuntimeError('Prepared image effect recorder differs')
if image_result.get('ee_service')!=a.ee_service:raise RuntimeError('Prepared image EE mode differs')
if image_result.get('release_lock_service')!=a.release_lock_service:raise RuntimeError('Prepared image release-lock mode differs')
sources=['spinal_native_fixture.h','check_spinal_native.c','spinal404a_error_fixture.h','check_spinal404a_error.c','ee4067_fixture.h','check_ee4067.c','ee40f6_fixture.h','check_ee40f6.c','ee4090_fixture.h','check_ee4090.c','native_pin_runtime.h','native_pin_contract.h','check_native_pin_contract.c','tcub_getpin_fixture.h','tcub_getpin_native_table.h','check_tcub_getpin.c','effect_getpin_fixture.h','effect_getpin_native_table.h','check_effect_getpin.c','effect_test_service.c','effect_request_probe.c','ee401b_fixture.h','check_ee401b.c','ee302a_fixture.h','check_ee302a.c','ee4036_fixture.h','check_ee4036.c','ee4000_fixture.h','check_ee4000.c','ee40cc_fixture.h','check_ee40cc.c','release_lock_test_service.c','release4049_fixture.h','check_release4049.c','storage_observe.c','sd_block_fixture.h','sd_positional_io.h','sd_info_fixture.h',
 'storage_control_fixture.h','virtual_sd_backing.h','tcub_test_service.c','tcub_format3_fixture.h',
 'ee_test_service.c','ee_fixture.h','ee3036_fixture.h','check_ee_fixture.c','check_ee3036.c','ee4029_fixture.h','check_ee4029.c',
 'prepare_backend_image.py','build_virtual_card_backend.py','candidate-07-modal-review.json','candidate-08-gray-review.json',
 'candidate-09-popup-swipe-review.json','candidate-10-popup-swipe-review.json']
if a.camera_pin_service:sources.extend(['camera_pin_test_service.c','camera_pin_getpin_fixture.h','camera_pin_getpin_native_table.h','check_camera_pin_getpin.c'])
sources.extend(['capture_id_protocol.h','capture_id_service.c','check_capture_id_protocol.c'])
sources.extend(['release9_fixture.h', 'check_release9.c'])
sources.extend(['tcub_regene_fixture.h', 'check_tcub_fixture.py'])
if a.dual_sd:sources.extend(['dual-sd-aliases.sh','mcmnd_test_service.c','mcmnd_fixture.h','check_mcmnd_fixture.c'])
if a.menu_candidate=='candidate-11-menus':sources.append('candidate-11-menus-review.json')
if a.menu_candidate=='candidate-12-header':sources.append('candidate-12-header-review.json')
if a.menu_candidate=='candidate-13-header-model':sources.append('candidate-13-header-model-review.json')
if a.menu_candidate=='candidate-14-nav-contract':sources.append('candidate-14-nav-contract-review.json')
if a.menu_candidate=='candidate-15-swipe-leave':sources.append('candidate-15-swipe-leave-review.json')
report={'scope':'PC-only reproducible virtual SD adapter build; not camera install package',
 'camera_pin_service':a.camera_pin_service,'pin_connect':a.pin_connect,'tcub_getpin':a.tcub_getpin,'effect_service':a.effect_service,'effect_probe':a.effect_probe,'stock_menu_probe':a.stock_menu_probe,'observer_profile':a.observer_profile,
 'observer_glibc_versions':glibc_versions,
 'observer_source_sha256':{x.name:hashlib.sha256(x.read_bytes()).hexdigest() for x in (D/observer_dir).iterdir() if x.is_file() and x.suffix in ('.h','.c')},
 'observer_sha256':hashlib.sha256((D/observer_dir/'libuiobserve.so').read_bytes()).hexdigest(),
 'release_lock_service':a.release_lock_service,
 'image':a.image,'menu_candidate':a.menu_candidate,'ee_service':a.ee_service,'commands':commands,
 'image_result_sha256':hashlib.sha256(image_result_path.read_bytes()).hexdigest(),
 'source_sha256':{n:hashlib.sha256((D/n).read_bytes()).hexdigest() for n in sources}}
(out/'virtual-card-build.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps({'image':a.image,'build_checks_passed':True,'report':str(out/'virtual-card-build.json')}))

