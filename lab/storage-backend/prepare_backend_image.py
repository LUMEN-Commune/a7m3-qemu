"""Prepare an isolated PC test initramfs; do not mutate the live stock tree."""
from pathlib import Path
import argparse,hashlib,json,shutil,subprocess
from check_initramfs_devices import check
from check_guest_executable import check_guest_executable,check_guest_dependencies

root=Path('/project'); delivery=Path('/delivery/test-backend')
p=argparse.ArgumentParser();p.add_argument('--name',default='capture-id-test-01');p.add_argument('--touch-operation',action='store_true');p.add_argument('--observer',type=Path,help='Explicit isolated PC observation/rendering library');p.add_argument('--dmm-probe',action='store_true');p.add_argument('--vdf-aspect',help='Two explicit synthetic protocol aspect bytes, each 0, 1 or 2');p.add_argument('--upm-boot-words',help='Six explicit PC boot-query state words; no power-control service');p.add_argument('--native-stack-kib',type=int,choices=(2048,8192),help='PC native process startup stack limit only; original libraries unchanged');p.add_argument('--mic-query-absent-audio',action='store_true',help='Original CP-derived query codec with explicit absent-audio test inputs');p.add_argument('--vdf-black-frame',action='store_true');p.add_argument('--vdf-face-frame',action='store_true');p.add_argument('--vdf-request-limit',type=int,default=256);p.add_argument('--vdf-focus-idle-stop',action='store_true');p.add_argument('--vdf-focus-pending-frame',action='store_true');vdf=p.add_mutually_exclusive_group();vdf.add_argument('--vdf-probe',action='store_true');vdf.add_argument('--vdf-service',help='Five explicit synthetic panel-state bytes, each 0 or 1');p.add_argument('--tcub-probe',action='store_true');p.add_argument('--tcub-regene-empty',action='store_true');p.add_argument('--tcub-regene-format3',action='store_true');p.add_argument('--virtual-sd-card',action='store_true');p.add_argument('--storage-observe',action='store_true');p.add_argument('--storage-control-probe',action='store_true');p.add_argument('--storage-control-fixture',action='store_true');p.add_argument('--virtual-sd-slot',choices=('a','b'),default='a');p.add_argument('--mcmnd-probe',action='store_true');p.add_argument('--mcmnd-service',choices=('register-only','virtual-sd-a','virtual-sd-b'));p.add_argument('--storage-mount-basic',action='store_true');p.add_argument('--mcmnd-device-id',type=lambda v:int(v,0),choices=(0x101,0x102,0x103));p.add_argument('--storage-card-info',action='store_true');p.add_argument('--menu-candidate',choices=('candidate-07-modal','candidate-08-gray','candidate-09-popup-swipe','candidate-10-popup-swipe','candidate-15-swipe-leave','candidate-v10-fresh-stock-fnq-r5','candidate-fn-source-port-01','candidate-fn-source-port-20','candidate-fn-source-port-19','candidate-fn-source-port-18','candidate-fn-source-port-17','candidate-fn-source-port-16','candidate-fn-source-port-15','candidate-fn-source-port-14','candidate-fn-source-port-13','candidate-fn-source-port-12','candidate-fn-source-port-11','candidate-fn-source-port-10','candidate-fn-source-port-09','candidate-fn-source-port-08','candidate-fn-source-port-07','candidate-fn-source-port-06','candidate-fn-source-port-05','candidate-fn-source-port-04','candidate-fn-source-port-03','candidate-fn-source-port-02','candidate-14-nav-contract','candidate-13-header-model','candidate-12-header','candidate-11-menus'));p.add_argument('--ee-service',choices=('record-only-no-replies','synthetic-ee-start','synthetic-ee-3036','synthetic-ee-startup'));p.add_argument('--release-lock-service',choices=('record-only-no-replies','synthetic-release-4049','synthetic-release-4049-spinal-error','synthetic-release-4049-spinal-native'));p.add_argument('--effect-probe',action='store_true');p.add_argument('--effect-service',choices=('synthetic-native-pin-defaults',));p.add_argument('--tcub-getpin',action='store_true');p.add_argument('--pin-connect',action='store_true');p.add_argument('--camera-pin-service',action='store_true')
p.add_argument('--pc-kasha', type=Path, help='Use this KASHA candidate in the isolated PC root filesystem')
p.add_argument('--dual-sd', action='store_true', help='Use both project virtual SD cards')
p.add_argument('--sd-insertion', choices=('cached','add-slot1','insert-both'), default='cached')
p.add_argument('--slot1-fat16', action='store_true', help='Use the standard-capacity FAT16 card for Slot 1')
args=p.parse_args()
if args.slot1_fat16 and not args.dual_sd:raise ValueError('The Slot 1 FAT16 disk requires dual SD')
if args.sd_insertion != 'cached' and not args.dual_sd:raise ValueError('Media insertion events require two storage devices')
if args.camera_pin_service and not args.pin_connect:raise ValueError('Camera pins require original pin runtime')
if args.pin_connect and not (args.tcub_getpin and args.effect_service):raise ValueError('Pin connect requires both existing owners')
if args.tcub_getpin and not args.tcub_regene_format3:raise ValueError('TCUB pin adapter requires existing format3 queue owner')
if args.effect_probe and args.effect_service:raise ValueError('One explicit effect queue owner required')
if args.storage_control_fixture and (not args.storage_observe or args.storage_control_probe):raise ValueError('Choose one explicit storage control mode')
if args.mcmnd_probe and args.mcmnd_service:raise ValueError('One MCMND queue consumer only')
if (args.mcmnd_service in ('virtual-sd-a','virtual-sd-b'))!=(args.mcmnd_device_id is not None):raise ValueError('Explicit observed MCMND device ID required for virtual SD')
if args.mcmnd_service and not args.virtual_sd_card:raise ValueError('MCMND test requires explicit virtual card')
if args.mcmnd_device_id is not None and args.mcmnd_service!='virtual-sd-'+args.virtual_sd_slot:raise ValueError('MCMND backing slot must match block aliases')
if args.storage_mount_basic and not args.storage_control_fixture:raise ValueError('Basic mount requires control fixture')
if args.storage_card_info and not args.storage_mount_basic:raise ValueError('Card info requires basic virtual mount')
if args.dual_sd and not (args.virtual_sd_card and args.storage_card_info and args.mcmnd_service=='virtual-sd-a'):
    raise ValueError('Dual SD needs raw card, filesystem, card properties and media-change services')
if args.storage_control_probe and not args.storage_observe:raise ValueError('Control probe requires observer')
if args.storage_observe and (not args.virtual_sd_card or not args.native_stack_kib):raise ValueError('Storage observation requires explicit PC SD/native-stack image')
if sum((args.tcub_probe,args.tcub_regene_empty,args.tcub_regene_format3))>1:raise ValueError('One TCUB queue consumer only')
if not 256<=args.vdf_request_limit<=65536:raise ValueError('Bounded VDF request limit must be256..65536')
if args.vdf_request_limit!=256 and not args.vdf_service:raise ValueError('VDF request limit requires service')
upm_words=None
if args.upm_boot_words is not None:
    upm_words=[int(v,0) for v in args.upm_boot_words.split(',')]
    if len(upm_words)!=6 or any(not 0<=v<=0xffffffff for v in upm_words):
        raise ValueError('Six explicit uint32 UPM fixture words required')
if args.vdf_service is not None and (len(args.vdf_service)!=5 or any(c not in '01' for c in args.vdf_service)):
    raise ValueError('Five explicit synthetic panel bits required')
if args.vdf_aspect is not None and (not args.vdf_service or len(args.vdf_aspect)!=2 or any(c not in '012' for c in args.vdf_aspect)):
    raise ValueError('Aspect requires VDF service and two protocol enum bytes')
if args.vdf_focus_idle_stop and args.vdf_focus_pending_frame:raise ValueError('Choose one explicit focus drawing fixture')
if (args.vdf_black_frame or args.vdf_focus_idle_stop or args.vdf_focus_pending_frame or args.vdf_face_frame) and not args.vdf_service:raise ValueError('Display fixtures require VDF service')
if not args.name.replace('-','').isalnum():raise ValueError('Simple output name required')
if args.dmm_probe:
    raise ValueError('Retired consuming DMM probe: steals native kernel service requests; run173534 caused close timeout and grm_ma dmm_if.c:281. Use non-consuming observation.')
out=root/'work'/args.name
out.mkdir(exist_ok=False)
image=out/'rootfs'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
pins={'libObj.so':'1117453a969c9dedeb9bf6b006514fd9c2644a79085590a797189df109d64d23',
      'viewUnified2.so':'f561a1e5fa0d10d55727dd4a10ced97c9613b698a40b489ff9317634485e5129',
      'dataflowInfraFramework.so':'ad77c2ffd1497d919b401c0d8582eb5fad4c0cf807e109e1ec3fa87adc389780'}
candidate_manifest_sha256='2f3ec18db4e8245622e69fc99cd28f8c726f9fe4d8cd7c0a6396be9755219e0e'
candidate_review_sha256='f8f9fcbbac41d44fdb84cea01c1c30856b6e8ccffa22484a626aa467a649c5bc'
candidate_review_classification='OFFLINE V6 WHOLE-ELF REVIEW - NOT_INSTALLABLE'
candidate_outputs={
    'libObj.so':{'size':21115824,'sha256':'5717f6943cf8aac794d4185e25bad0bedc441f41a18534333c44efbd51153f71'},
    'viewUnified2.so':{'size':12424180,'sha256':'067a007142ab3532c44e5a10a858d301237cb60272de381d840eaad7a95bbef0'},
    'libmenu_receiver404.so':{'size':12364,'sha256':'d8bb95551629e9392406c6a4ca963abb3409a7b213abdcb76cfa80fd0a368dd2'}}
candidate_stock_inputs={
    'libObj.so':{'size':19825596,'sha256':pins['libObj.so']},
    'viewUnified2.so':{'size':10854816,'sha256':pins['viewUnified2.so']},
    'CautionConfig.so':{'size':10206464,'sha256':'0b9f2b855c032fc36cc83386a1fe706a8b59042e52702035a7d1a293b4e9f8a0'}}
if args.menu_candidate=='candidate-08-gray':
    candidate_manifest_sha256='1bbf615b2f33bd9e6b2be5fce39d3d9423ed940ec3b26a5af567888380c2fd1e'
    candidate_review_sha256='4c2b6d5b18833fad053e67a7943540972cfbfa682dc6620063589363a4671bb2'
    candidate_outputs['libmenu_receiver404.so']={
        'size':12364,'sha256':'758caf7bc9c739ea039beafd1780206f0e63635bca05b302367bc7c31d8f5477'}
if args.menu_candidate=='candidate-09-popup-swipe':
    candidate_manifest_sha256='072d3f93e591724c83265f236e82f19c20c9f2b6aff703e4e785ada53850cd15'
    candidate_review_sha256='8c3f4e652bfc3cbdde7d09090008d141b662e98e6a3d7f49b8b41df837948e49'
    candidate_review_classification='PC MENU ELF REVIEW - NOT_INSTALLABLE'
    candidate_outputs={
        'libObj.so':{'size':21116096,'sha256':'4ce85914a186be0601a10a17d5009b442cfb60c75c29852016d6ffcee810bfc8'},
        'viewUnified2.so':{'size':12424616,'sha256':'996442ba5ace80249d47ae16bfa04c8145c9b26b0778997ceacca06f9b79144d'},
        'libmenu_receiver404.so':{'size':18452,'sha256':'9081e3cdd40e3dc7103798aa4d4e12c04a5750aeb8f627ac74e6525342c27169'}}
if args.menu_candidate=='candidate-10-popup-swipe':
    candidate_manifest_sha256='4dd97716ab4a233252971a01a6e15360b698304f9ce1e10f42cb17a68892fba8'
    candidate_review_sha256='4127c03db20d827587d1bdd168f4c43e21591eb7b0f14ac2b9a11c509601d7bb'
    candidate_review_classification='PC MENU ELF REVIEW - NOT_INSTALLABLE'
    candidate_outputs={'libObj.so': {'size': 21116096, 'sha256': '4ce85914a186be0601a10a17d5009b442cfb60c75c29852016d6ffcee810bfc8'}, 'viewUnified2.so': {'size': 12424616, 'sha256': '996442ba5ace80249d47ae16bfa04c8145c9b26b0778997ceacca06f9b79144d'}, 'libmenu_receiver404.so': {'size': 18452, 'sha256': '881a130a0c2e15953301fba4f4b21de76a266e567128e6eaadc04f4638623ec9'}}
if args.menu_candidate=='candidate-11-menus':
    candidate_manifest_sha256='2216a62acb0c988de6b9363fbc484b8d10399b52fa59ac6fda9849c1eb0ef00c'
    candidate_review_sha256='eda2c6d996e49f7ccc01bd045bf6c8252d56fd977d09f6bb5e492143c23ee478'
    candidate_review_classification='PC MENU ELF REVIEW - NOT_INSTALLABLE'
    candidate_outputs={'libObj.so': {'size': 21116200, 'sha256': '64abf50aa909ba8d485f35f6ccdc0782e94906bca6c0298794bbd6fd5f6de5e8'}, 'viewUnified2.so': {'size': 12424864, 'sha256': 'eef5bdd03f17c1af78b9f4322731a567a8f5bd91650220f5e840505bcac39700'}, 'libmenu_receiver404.so': {'size': 23852, 'sha256': '382a3e53b55f4eb4c44008da730e7ed0ca4185158112153cad221c9b24ce1543'}}
if args.menu_candidate=='candidate-12-header':
    candidate_manifest_sha256='baa45b6ce00cece0a6b9529edf6e072a7092b2f532eaed5c92ce68190a4e9cb9'
    candidate_review_sha256='2ab5cbfdcd6f4a48551d1cdd8f63accf6c1202355bc0fb2234c80375d1515ce6'
    candidate_review_classification='PC MENU ELF REVIEW - NOT_INSTALLABLE'
    candidate_outputs={'libObj.so': {'size': 21116200, 'sha256': '64abf50aa909ba8d485f35f6ccdc0782e94906bca6c0298794bbd6fd5f6de5e8'}, 'viewUnified2.so': {'size': 12424864, 'sha256': 'eef5bdd03f17c1af78b9f4322731a567a8f5bd91650220f5e840505bcac39700'}, 'libmenu_receiver404.so': {'size': 23816, 'sha256': '6730e2cfa30957ca6b1f93f4dab6328a383b414b5550d935843a84bae10e931d'}}
if args.menu_candidate=='candidate-13-header-model':
    candidate_manifest_sha256='9ed7e115fa966b9870b44e77c310b33e83644a4d3b9d3ad9695142297bcc057e'
    candidate_review_sha256='d9200b67090da8c9942ed785d3a65370fb772b2bda549961939b32511cecf78e'
    candidate_review_classification='PC MENU ELF REVIEW - NOT_INSTALLABLE'
    candidate_outputs={'libObj.so': {'size': 21116200, 'sha256': '64abf50aa909ba8d485f35f6ccdc0782e94906bca6c0298794bbd6fd5f6de5e8'}, 'viewUnified2.so': {'size': 12424864, 'sha256': 'eef5bdd03f17c1af78b9f4322731a567a8f5bd91650220f5e840505bcac39700'}, 'libmenu_receiver404.so': {'size': 24008, 'sha256': '83d45d29da9bebf54d7608e65e61eff2b4164c8d5c9dae0bc884aa37aeffa5bd'}}
if args.menu_candidate=='candidate-14-nav-contract':
    candidate_manifest_sha256='84cb74fdf23b8fd0d7c951a9526916fd3d01731306b4bcb5a62a12d2463e57f9'
    candidate_review_sha256='c6d5f42cfee4cb62b88d408e65cb5af84b2c635b451c7c96c33a8105cc0fe962'
    candidate_review_classification='PC MENU ELF REVIEW - NOT_INSTALLABLE'
    candidate_outputs={'libObj.so': {'size': 21116200, 'sha256': '64abf50aa909ba8d485f35f6ccdc0782e94906bca6c0298794bbd6fd5f6de5e8'}, 'viewUnified2.so': {'size': 12424860, 'sha256': 'ed2f6f98926a9100c969165a7cc30a7e010f9039a22f6b9750c28d1f3cca9e47'}, 'libmenu_receiver404.so': {'size': 24008, 'sha256': '74206bc7bfc7500e5fb394844297d563e1fd725c1fa4b0fa84d4310076341885'}}
if args.menu_candidate=='candidate-15-swipe-leave':
    candidate_manifest_sha256='5a10d89780e62a86ce1bfb2d6d958dffe1fdf7ce38067e264086acc0647c6368'
    candidate_review_sha256='4660ab23d100bc7111041a957a1d3404132d05d84979c5846ba9fa09a06a7642'
    candidate_review_classification='PC MENU ELF REVIEW - NOT_INSTALLABLE'
    candidate_outputs={'libObj.so': {'size': 21116200, 'sha256': '64abf50aa909ba8d485f35f6ccdc0782e94906bca6c0298794bbd6fd5f6de5e8'}, 'viewUnified2.so': {'size': 12424860, 'sha256': 'ed2f6f98926a9100c969165a7cc30a7e010f9039a22f6b9750c28d1f3cca9e47'}, 'libmenu_receiver404.so': {'size': 24056, 'sha256': '0ec80326f5e6e8ce3d2f338e61fe8e84fe04dc76ed64d2704df27c84b1ebd432'}}
expected_menu_closure = 41
if args.menu_candidate == 'candidate-v10-fresh-stock-fnq-r5':
    candidate_manifest_sha256 = 'd8ab78c1020c33107e781c9219978850ef2a7d7a694d4628b05032c65c8b449c'
    candidate_review_sha256 = '84904553840e4a441edfc476cb54825a5703b1e74527fdb18be1bd5c1b10abfb'
    candidate_review_classification = 'OFFLINE FROZEN-R5 GUEST-ELF DEPENDENCY REVIEW - NOT_INSTALLABLE'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-01':
    candidate_manifest_sha256 = 'ba4c23ba5c6950ab13eba5b5265e8e978a0e532c1cef5f96083732c12b5c1861'
    candidate_review_sha256 = 'acfbfde5f7cfb8de5470a51cfcabe910ae51919b7bbf382c358fcf35f181eba1'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-20':
    candidate_manifest_sha256 = '9aba853166785da5389cb02846fafbcbc0bb3ea82bef125dcf3bc68ee2e35d85'
    candidate_review_sha256 = 'b98f50944c83db8378c88bfb98346cf191f632d3e3a2ee83406bba328fdf8831'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-19':
    candidate_manifest_sha256 = '9a5d5bc33867584ca0efea801b5540bdab6f9f3be7cfdcbe048bc0efa68ca377'
    candidate_review_sha256 = '2782ae5144e93f011ebce3cfc9b26fc8ef749c114eb471a28ef57ee2e3842947'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-18':
    candidate_manifest_sha256 = 'e092736793064a49066155ceb6056bd3e2f3bbe6f0ac508a155e6a7c0d224a74'
    candidate_review_sha256 = '9791ee1cd36464475d72037ae0bb81425baaf7bfdd73243d040255ab0e4f45d8'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-17':
    candidate_manifest_sha256 = 'f8f7efefe2e725dbc9276c806e609b64083e7011422eef135c1248fab0c75e42'
    candidate_review_sha256 = '09bb33be205305e5715d330060ab59c3e5794418a87a0dcccea5cc2108d98147'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-16':
    candidate_manifest_sha256 = '69fdb477c019af720ce92e9cf98f929501d7b5dc63d56b89f993cafb87c16239'
    candidate_review_sha256 = '79a51e460db53bac18a14dcebeb3fe6e71468b393c7e81e5e79e46b6304d19a0'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-15':
    candidate_manifest_sha256 = '452b5090e823eee1d418692a6f9c1e6e330042acae47184862f577efac00f95f'
    candidate_review_sha256 = '033e6c1c1f466db32f5f7de9cd9a77c41eccfe15e14fbcf4c73b2b4973d83f59'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-14':
    candidate_manifest_sha256 = 'aa6c73fe715b4495a7c68e6ec64fcb1d75d8e8cecae93995db6ccbcc21fcb84b'
    candidate_review_sha256 = 'aca6afa11691f16f8866dc7556f945574b787452087cf24661f20cc562e9cb23'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-13':
    candidate_manifest_sha256 = '3bd7ee9d476ed9dedd6053c2940d391b3f0b61a97b1e957ef787c479cd5358d2'
    candidate_review_sha256 = 'ac9ff21cba1ec1e66df302320f9cdae4b310e711327c95a93ba02f63a73d7417'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-12':
    candidate_manifest_sha256 = '8d680a1d6617308c6a55f76f9a83da912d276652b650a945d4995d1097ae3ecb'
    candidate_review_sha256 = '9e4465e986b691a57d7668cbeafa52d123958621a1d3f386ea5f65e92f0e65d3'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-11':
    candidate_manifest_sha256 = '116fd994f5466ec72037955d80967cb0c00489cba280f17ff8949e3d42450bdb'
    candidate_review_sha256 = 'c2d017e045f9ee7fd6733acaf497db0f0e9b298ae0a6614b6b3eb75435cc49a0'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-10':
    candidate_manifest_sha256 = 'f5f1314819f196514ee65baffd6e7e9368f0fee2c50e27c12602d8b0e3a0724a'
    candidate_review_sha256 = '6d8cd8fd602121087c84b37de0bdbe30353331993bcfb5637facda7d1b66fbfd'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-09':
    candidate_manifest_sha256 = '24a471ed774e8e11c4306aa4ee62f8a48de4a66af3bad1644cb4c55e54e56ff8'
    candidate_review_sha256 = '85675a074b2dc700dce921c58578b843535d4065fe8fca6ae89f5f31476f1335'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-08':
    candidate_manifest_sha256 = 'cf3ce75302381402574364af237a554a0516e531c4b5222dc7cc1e59a5efac1f'
    candidate_review_sha256 = '97cda0829bab5c8b88c817512d69ff3d5ceb37f3c3907ba6dcaf9f2059148597'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-07':
    candidate_manifest_sha256 = 'ec1d5b8da1c887bdb5d9433cdec80a950bd7d0fd906a59e5b783c6de0c08c7b2'
    candidate_review_sha256 = '23c2df0f488e7f1487670d5a6d9fd2337aa94f0ef9b134bebd2b450e5895771e'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-06':
    candidate_manifest_sha256 = '1623a550928cb47f68ce9e504853ca348bd3a9eaeb6ef4bcd3ebf69de7b41e79'
    candidate_review_sha256 = 'babfdd5456ecdb1bba84115ac3698a3cc40cbf0122dc76488eeb6a517feec619'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-05':
    candidate_manifest_sha256 = '14ca223e4693ce2b565165a8ee3b04d4d010c45e846357589ec8f12bb876316f'
    candidate_review_sha256 = 'ecdd579fa4267d225a31c20367bfa324d447e81ed56b2a5a94ca379f73d38995'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-04':
    candidate_manifest_sha256 = 'c8981ba2aed2c6dabd2edb0288ce6685180af4ba2fcbce2edfea1c0bd1d5b0be'
    candidate_review_sha256 = '5291cbd97347512379d3e51585d840b4183b6628ee80e07ae2c33d0626ac556a'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-03':
    candidate_manifest_sha256 = 'f93ed5d06d6061042d22dcdae41215352699d77962b5d0b357a2e6db567c7b8f'
    candidate_review_sha256 = '9acb0d324404ed4cc20ea70133286801f5991156c260e10441f9374e418e5e16'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
if args.menu_candidate == 'candidate-fn-source-port-02':
    candidate_manifest_sha256 = 'e2fafef4df05b0c149b2f21258e9bc5d91ef618dc066ce67635d17402105324b'
    candidate_review_sha256 = '7cde442f29068c4919f4eb653fcc27f8ca66f2c9df8c5de18c0b1ebddfb5bda8'
    candidate_review_classification = 'PC MENU RECEIVER SOURCE PORT - GUEST ELF REVIEW'
    expected_menu_closure = 50
    _profile = Path('/delivery') / args.menu_candidate / 'integration-manifest.json'
    if _profile.is_symlink() or sha(_profile) != candidate_manifest_sha256:
        raise ValueError('Reviewed Fn profile identity differs')
    _frozen = json.loads(_profile.read_text())
    candidate_outputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['outputs'].items()}
    candidate_stock_inputs = {k: {'size': v['size'], 'sha256': v['sha256']} for k,v in _frozen['inputs'].items()}
source=root/'work/initramfs-ui'
observer_baseline=sha(source/'usr/lib/libuiobserve.so')
if args.observer:
    observer=args.observer.resolve()
    if not observer.is_file() or not observer.is_relative_to(delivery.resolve()):
        raise ValueError('Observer must be an existing isolated test-backend artifact')
for name,digest in pins.items():
    if sha(source/'usr/lib'/name)!=digest:raise RuntimeError('Stock library differs: '+name)
menu_candidate=None
if args.menu_candidate:
    candidate=Path('/delivery')/args.menu_candidate
    manifest_path=candidate/'integration-manifest.json'
    review_path=delivery/(args.menu_candidate+'-review.json')
    if candidate.is_symlink() or not candidate.is_dir():raise RuntimeError('Pinned menu candidate directory missing')
    if manifest_path.is_symlink() or not manifest_path.is_file() or sha(manifest_path)!=candidate_manifest_sha256:
        raise RuntimeError('Pinned menu candidate manifest differs')
    if review_path.is_symlink() or not review_path.is_file() or sha(review_path)!=candidate_review_sha256:
        raise RuntimeError('Pinned independent menu review differs')
    manifest=json.loads(manifest_path.read_text())
    review=json.loads(review_path.read_text())
    manifest_outputs=manifest.get('outputs',{})
    manifest_inputs=manifest.get('inputs',{})
    if set(manifest_outputs)!=set(candidate_outputs) or any(
            manifest_outputs[name].get('filename')!=name or
            manifest_outputs[name].get('size')!=item['size'] or
            manifest_outputs[name].get('sha256')!=item['sha256']
            for name,item in candidate_outputs.items()):
        raise RuntimeError('Pinned menu candidate output manifest differs')
    if set(manifest_inputs)!=set(candidate_stock_inputs) or any(
            manifest_inputs[name].get('size')!=item['size'] or
            manifest_inputs[name].get('sha256')!=item['sha256']
            for name,item in candidate_stock_inputs.items()):
        raise RuntimeError('Pinned menu candidate stock-input manifest differs')
    for name,item in candidate_stock_inputs.items():
        stock_file=source/'usr/lib'/name
        if stock_file.is_symlink() or not stock_file.is_file() or stock_file.stat().st_size!=item['size'] or sha(stock_file)!=item['sha256']:
            raise RuntimeError('Pinned menu stock input differs: '+name)
    for name,item in candidate_outputs.items():
        candidate_file=candidate/name
        if candidate_file.is_symlink() or not candidate_file.is_file() or candidate_file.stat().st_size!=item['size'] or sha(candidate_file)!=item['sha256']:
            raise RuntimeError('Pinned menu candidate file differs: '+name)
    review_manifest=review.get('manifest',{})
    review_closure=review.get('cle',{}).get('final',{})
    if (review.get('status')!='passed' or
            review.get('classification')!=candidate_review_classification or
            review_manifest.get('identity')!={'size':manifest_path.stat().st_size,'sha256':candidate_manifest_sha256} or
            review_manifest.get('frozen_outputs')!=candidate_outputs or
            review_manifest.get('verified_stock_inputs')!=candidate_stock_inputs or
            review_closure.get('elf_object_count')!=expected_menu_closure or
            review_closure.get('actual_elf_closure')!=expected_menu_closure or
            review_closure.get('non_system_missing')!=[] or
            'libmenu_receiver404.so' not in review_closure.get('elf_objects',[]) or
            review.get('device_operations') is not False or
            review.get('installation_performed') is not False or
            review.get('physical_camera_acceptance') is not False):
        raise RuntimeError('Pinned independent menu review contract differs')
    menu_candidate={'name':args.menu_candidate,
        'manifest_sha256':candidate_manifest_sha256,
        'independent_review_sha256':candidate_review_sha256,
        'stock_inputs':candidate_stock_inputs,'outputs':candidate_outputs}
baseline='7cfa7c469664994cb96f2ebf455163bb4f837eebfc238b45dc00d0a5a05cde55'
for name in ('Backup.bin','Backup.bak'):
    if sha(source/'setting'/name)!=baseline:raise RuntimeError('PC baseline differs')
state=out/'fakeroot.state'
subprocess.run(['fakeroot','-i',str(root/'work/fakeroot.state'),'-s',str(state),'--',
    'cp','-a','--reflink=auto',str(source),str(image)],check=True)
shutter_audio = None
if args.pc_kasha:
    relative = Path('usr/share/avsystemsound/Dslr_Emnt_High_10FPS_Kasha.bin')
    placed = image / relative
    sound_table = (placed.parent / 'beeplist.txt').read_text()
    expected = ['BEEP_ID_KASHA', '0x0003', 'PIN', placed.name, 'AA_RT', '6', '3']
    if not any(row.split()[:7] == expected for row in sound_table.splitlines()):
        raise ValueError('Original KASHA slot differs')
    original = 'af5ee85594e2b455053e69b9932070a6038406686ac549de4fbd2c54b130d03f'
    if placed.is_symlink() or sha(placed) != original or placed.samefile(source / relative):
        raise ValueError('Expected an independent copy of the original 4.04 slot')
    audio_bytes = args.pc_kasha.read_bytes()
    if len(audio_bytes) != placed.stat().st_size or len(audio_bytes) != 2944:
        raise ValueError('The KASHA slot requires 2944 bytes')
    placed.write_bytes(audio_bytes)
    digest = hashlib.sha256(audio_bytes).hexdigest()
    if sha(placed) != digest or sha(source / relative) != original:
        raise RuntimeError('Guest audio staging readback failed')
    shutter_audio = {'slot': 'KASHA', 'path': '/' + relative.as_posix(),
                     'stock_sha256': original, 'candidate_sha256': digest, 'bytes': len(audio_bytes)}
if menu_candidate:
    image_lib=image/'usr/lib'
    if (image_lib/'libmenu_receiver404.so').exists() or (image_lib/'libmenu_receiver404.so').is_symlink():
        raise RuntimeError('Unexpected stock receiver library')
    staged={}
    for name,item in candidate_outputs.items():
        target=image_lib/name
        target_mode=(target.stat().st_mode&0o7777) if target.is_file() else 0o644
        temporary=image_lib/('.'+name+'.candidate-07-modal.tmp')
        if temporary.exists() or temporary.is_symlink():raise RuntimeError('Unexpected stale menu staging file: '+name)
        shutil.copyfile(candidate/name,temporary)
        temporary.chmod(target_mode)
        if temporary.stat().st_size!=item['size'] or sha(temporary)!=item['sha256'] or (temporary.stat().st_mode&0o7777)!=target_mode:
            raise RuntimeError('Menu staging readback differs: '+name)
        staged[name]=(temporary,target_mode)
    for name,(temporary,_) in staged.items():temporary.replace(image_lib/name)
    for name,item in candidate_outputs.items():
        if sha(image_lib/name)!=item['sha256'] or (image_lib.joinpath(name).stat().st_mode&0o7777)!=staged[name][1]:
            raise RuntimeError('Menu image readback differs: '+name)
if args.observer:
    (image/'usr/lib/libuiobserve.so').write_bytes(observer.read_bytes())
profile=Path('/delivery/pc-profile-touch-historical.bin')
if sha(profile)!='df63cb8242bff23c303b884ec009626f3e6a818fada3949c9ccce8f5de31f7b9':
    raise RuntimeError('Historical PC fixture differs')
if args.touch_operation:
    profile=Path('/delivery/pc-profile-touch-operation-on.bin')
    profile_report=json.loads(profile.with_suffix('.json').read_text())
    if profile_report['source_sha256']!='df63cb8242bff23c303b884ec009626f3e6a818fada3949c9ccce8f5de31f7b9' or profile_report['changed_properties']!=['01070871'] or sha(profile)!=profile_report['output_sha256']:
        raise RuntimeError('Explicit ordinary TouchOperation fixture differs')
for name in ('Backup.bin','Backup.bak'):(image/'setting'/name).write_bytes(profile.read_bytes())
binary=image/'usr/bin/a7-capture-id-test'
if binary.exists():raise RuntimeError('Unexpected existing test executable')
binary.write_bytes((delivery/'capture-id-test').read_bytes()); binary.chmod(0o755)
init=(root/'source/initramfs/init-ui.sh').read_text()
anchor='LD_PRELOAD=/usr/lib/libuiobserve.so /usr/bin/bootin.elf'
if init.count(anchor)!=1:raise RuntimeError('Init anchor differs')
if shutter_audio:
    resource = shutter_audio['path']
    init = init.replace(anchor, 'echo A7M3_PC_KASHA_READBACK\n/bin/busybox sha256sum ' + resource + '\n' + anchor)
init=init.replace(anchor,
    '/usr/bin/a7-capture-id-test --synthetic-table-service &\n'
    'echo "A7M3_SYNTHETIC_CP_SERVICE_PID=$!"\n'+anchor)
if args.vdf_probe:
    probe=image/'usr/bin/a7-vdf-request-probe'
    if probe.exists():raise RuntimeError('Unexpected VDF probe executable')
    probe.write_bytes((delivery/'vdf-request-probe').read_bytes());probe.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-vdf-request-probe --record-only-no-replies &\n'+anchor)
if args.vdf_service:
    service=image/'usr/bin/a7-vdf-test'
    if service.exists():raise RuntimeError('Unexpected VDF test executable')
    service.write_bytes((delivery/'vdf-test-service').read_bytes());service.chmod(0o755)
    aspect_option=(' --synthetic-panel-aspect='+args.vdf_aspect) if args.vdf_aspect else ''
    face_option=' --synthetic-face-frame=immediate-state' if args.vdf_face_frame else ''
    black_option=' --synthetic-black-frame=full640x480' if args.vdf_black_frame else ''
    focus_option=(' --synthetic-focus-drawing=pending-frame' if args.vdf_focus_pending_frame else (' --synthetic-focus-drawing=idle-stop-only' if args.vdf_focus_idle_stop else ''))
    init=init.replace(anchor,'/usr/bin/a7-vdf-test --synthetic-panel-state='+args.vdf_service+aspect_option+black_option+focus_option+face_option+' --request-limit='+str(args.vdf_request_limit)+' &\n'+anchor)
if args.dmm_probe:
    probe=image/'usr/bin/a7-dmm-request-probe'
    if probe.exists():raise RuntimeError('Unexpected DMM probe executable')
    probe.write_bytes((delivery/'dmm-request-probe').read_bytes());probe.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-dmm-request-probe --record-only-no-replies &\n'+anchor)
if upm_words is not None:
    upm_service=image/'usr/bin/a7-upm-boot-query'
    if upm_service.exists():raise RuntimeError('Unexpected existing UPM test executable')
    upm_service.write_bytes((delivery/'upm-boot-service').read_bytes());upm_service.chmod(0o755)
    option='--synthetic-boot-words='+','.join(str(v) for v in upm_words)
    init=init.replace(anchor,
        '/usr/bin/a7-upm-boot-query --service '+option+' &\n'
        'echo "A7M3_SYNTHETIC_UPM_SERVICE_PID=$!"\n'
        'upm_wait=0\n'
        'while [ ! -r /tmp/a7-upm-query.ready ]; do\n'
        '    upm_wait=$((upm_wait+1))\n'
        '    [ "$upm_wait" -le 100 ] || exit 1\n'
        '    sleep 0.1\n'
        'done\n'
        '/usr/bin/a7-upm-boot-query --client-test '+option+' || exit 1\n'+anchor)
if args.mic_query_absent_audio:
    mic_service=image/'usr/bin/a7-mic-query'
    if mic_service.exists():raise RuntimeError('Unexpected existing Mic query executable')
    mic_service.write_bytes((delivery/'mic-query-service').read_bytes());mic_service.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-mic-query --synthetic-audio-capabilities-absent &\n'+anchor)
if args.tcub_probe:
    probe=image/'usr/bin/a7-tcub-probe'
    if probe.exists():raise RuntimeError('Unexpected existing TCUB probe')
    probe.write_bytes((delivery/'tcub-request-probe').read_bytes());probe.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-tcub-probe --record-only-no-replies &\n'+anchor)
if args.tcub_regene_empty or args.tcub_regene_format3:
    tcub_service=image/'usr/bin/a7-tcub-test'
    if tcub_service.exists():raise RuntimeError('Unexpected existing TCUB test')
    tcub_service.write_bytes((delivery/'tcub-test-service').read_bytes());tcub_service.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-tcub-test --'+('synthetic-regene-format3' if args.tcub_regene_format3 else 'synthetic-regene-empty')+(' --synthetic-getpin-defaults' if args.tcub_getpin else '')+(' --synthetic-pin-connect' if args.pin_connect else '')+' &\n'+anchor)
if args.mcmnd_probe:
    probe=image/'usr/bin/a7-mcmnd-probe'
    if probe.exists():raise RuntimeError('Unexpected existing MCMND probe')
    probe.write_bytes((delivery/'mcmnd-request-probe').read_bytes());probe.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-mcmnd-probe --record-only-no-replies &\n'+anchor)
if args.mcmnd_service:
    service=image/'usr/bin/a7-mcmnd-test'
    if service.exists():raise RuntimeError('Unexpected existing MCMND service')
    service.write_bytes((delivery/'mcmnd-test-service').read_bytes());service.chmod(0o755)
    service_option=args.mcmnd_service+('='+hex(args.mcmnd_device_id) if args.mcmnd_device_id is not None else '')
    if args.dual_sd:
        service_option={'cached':'dual-sd', 'add-slot1':'dual-sd-hot-insert', 'insert-both':'dual-sd-insert-edge'}[args.sd_insertion]
    init=init.replace(anchor,'/usr/bin/a7-mcmnd-test --'+service_option+' &\n'+anchor)
if args.ee_service:
    service=image/'usr/bin/a7-ee-test'
    if service.exists():raise RuntimeError('Unexpected existing EE service')
    service.write_bytes((delivery/'ee-test-service').read_bytes());service.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-ee-test --'+args.ee_service+' &\n'+anchor)
if args.camera_pin_service:
    service=image/'usr/bin/a7-camera-pin-test'
    if service.exists():raise RuntimeError('Unexpected existing Camera pin service')
    service.write_bytes((delivery/'camera-pin-test-service').read_bytes());service.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-camera-pin-test --synthetic-native-pin-defaults --synthetic-pin-connect &\n'+anchor)
if args.effect_service:
    service=image/'usr/bin/a7-effect-test'
    if service.exists():raise RuntimeError('Unexpected existing effect service')
    service.write_bytes((delivery/'effect-test-service').read_bytes());service.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-effect-test --'+args.effect_service+(' --synthetic-pin-connect' if args.pin_connect else '')+' &\n'+anchor)
if args.effect_probe:
    service=image/'usr/bin/a7-effect-probe'
    if service.exists():raise RuntimeError('Unexpected existing effect recorder')
    service.write_bytes((delivery/'effect-request-probe').read_bytes());service.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-effect-probe --record-only-no-replies &\n'+anchor)
if args.release_lock_service:
    service=image/'usr/bin/a7-release-lock-test'
    if service.exists():raise RuntimeError('Unexpected existing release-lock service')
    service.write_bytes((delivery/'release-lock-test-service').read_bytes());service.chmod(0o755)
    init=init.replace(anchor,'/usr/bin/a7-release-lock-test --'+args.release_lock_service+' &\n'+anchor)
if args.native_stack_kib is not None:
    native_launch=anchor+" 'target=qemu ' dmode=3 amode=normal &"
    if init.count(native_launch)!=1:raise RuntimeError('Native subprocess launch anchor differs')
    init=init.replace(native_launch,
        '(\n'
        f'    ulimit -s {args.native_stack_kib} || exit 1\n'
        '    echo "A7M3_PC_NATIVE_STACK_KIB=$(ulimit -s)"\n'
        '    export LD_PRELOAD=/usr/lib/libuiobserve.so\n'
        "    exec /usr/bin/bootin.elf 'target=qemu ' dmode=3 amode=normal\n"
        ') &')
if args.virtual_sd_card:
    card=root/'work/virtual-card-01/card.img'
    kernel=root/'work/kbuild-sd-01/arch/arm/boot/Image'
    kr=json.loads((root/'work/kbuild-sd-01/result.json').read_text())
    if card.is_symlink() or not card.is_file() or card.stat().st_size!=536870912 or sha(kernel)!=kr['sha256']:
        raise RuntimeError('Verified project-only SD card/kernel required')
    if args.dual_sd:
        card1_dir = 'virtual-card-slot1-1g-fat16' if args.slot1_fat16 else 'virtual-card-slot1-1g'
        card1 = root/'work'/card1_dir/'card.img'
        if (card1.is_symlink() or not card1.is_file() or card1.stat().st_size != 1 << 30
                or card1.samefile(card)):
            raise RuntimeError('Slot 1 requires its own 1 GiB disk image')
        hw = Path('/opt/a7-dual-sd')
        kernel = hw/'kernel/Image.dual-sd'
        dual_debug = hw/'kernel/vmlinux.dual-sd'
        dual_qemu = hw/'bin/qemu-system-arm.dual-sd'
        sums = {Path(rest.lstrip(' *')).name: digest
                for digest,rest in (line.split(maxsplit=1) for line in (hw/'SHA256SUMS').read_text().splitlines() if line.strip())}
        for artifact in (kernel, dual_debug, dual_qemu):
            if not artifact.is_file() or sha(artifact) != sums.get(artifact.name):
                raise RuntimeError('Dual-slot machine artifact differs: ' + artifact.name)
    anchor_mount='mount -t devtmpfs devtmpfs /dev || exit 1'
    if init.count(anchor_mount)!=1:raise RuntimeError('Guest devtmpfs anchor differs')
    aliases = '''
card_wait=0
while [ ! -b /dev/mmcblk0p1 ]; do
    card_wait=$((card_wait+1))
    [ "$card_wait" -le 100 ] || exit 1
    sleep 0.1
done
[ ! -e /dev/mmca ] && [ ! -e /dev/mmcaa ] || exit 1
ln -s mmcblk0 /dev/mmca || exit 1
ln -s mmcblk0p1 /dev/mmcaa || exit 1
echo A7M3_PC_VIRTUAL_SD_RAW_ALIASES_READY
'''
    if args.dual_sd:
        aliases = '\n' + (delivery / 'dual-sd-aliases.sh').read_text() + '\n'
    init=init.replace(anchor_mount,anchor_mount+aliases)
if args.virtual_sd_card and args.virtual_sd_slot=='b':
    init=init.replace('/dev/mmca','/dev/mmcb')
if args.storage_control_probe or args.storage_control_fixture:
    raw_ready='echo A7M3_PC_VIRTUAL_SD_RAW_ALIASES_READY'
    if init.count(raw_ready)!=1:raise RuntimeError('SD raw node anchor differs')
    init=init.replace(raw_ready,raw_ready+'''
# Diagnostic only: real ioctl still returns ENOTTY; no success emulation.
ln -s null /dev/mmca-char || exit 1
ln -s null /dev/mmcb-char || exit 1
ln -s null /dev/mmcc-char || exit 1
echo A7M3_PC_CONTROL_PROBE_ENOTTY_ONLY
''')
if args.storage_control_fixture:
    init=init.replace('echo A7M3_PC_CONTROL_PROBE_ENOTTY_ONLY','echo A7M3_PC_CONTROL_TRACE_REJECT_PCI_FIXTURE')
    init=init.replace('export LD_PRELOAD=/usr/lib/libuiobserve.so',
        'export A7_PC_STORAGE_FIXTURE=trace-reject-pci-only\n    export LD_PRELOAD=/usr/lib/libuiobserve.so')
    if args.storage_mount_basic:init=init.replace('A7_PC_STORAGE_FIXTURE=trace-reject-pci-only','A7_PC_STORAGE_FIXTURE=sd-'+args.virtual_sd_slot+'-mount-basic')
    if args.storage_card_info:init=init.replace('A7_PC_STORAGE_FIXTURE=sd-'+args.virtual_sd_slot+'-mount-basic','A7_PC_STORAGE_FIXTURE=sd-'+args.virtual_sd_slot+'-card-info')
    if args.dual_sd:init=init.replace('A7_PC_STORAGE_FIXTURE=sd-a-card-info','A7_PC_STORAGE_FIXTURE=dual-sd-card-info')
if args.storage_observe:
    (image/'usr/lib/libpcstorageobserve.so').write_bytes((delivery/'libpcstorageobserve.so').read_bytes())
    preload='export LD_PRELOAD=/usr/lib/libuiobserve.so'
    if init.count(preload)!=1:raise RuntimeError('Native preload anchor differs')
    init=init.replace(preload,preload+':/usr/lib/libpcstorageobserve.so')
if args.menu_candidate == 'candidate-v10-fresh-stock-fnq-r5':
    entry = 'exec /usr/bin/bootin.elf'
    if init.count(entry) != 1:
        raise ValueError('Expected one native application entry')
    init = init.replace(entry, 'export LD_DEBUG=files,versions\n    ' + entry)
(image/'init').write_text(init); (image/'init').chmod(0o755)
guest_executable_checks=[check_guest_executable(candidate,image) for candidate in sorted((image/'usr/bin').glob('a7-*')) if candidate.is_file()]
if args.storage_observe:guest_executable_checks.append(check_guest_dependencies(image/'usr/lib/libpcstorageobserve.so',image))
menu_dependency_checks=[]
if menu_candidate:
    menu_dependency_checks=[check_guest_dependencies(image/'usr/lib'/name,image) for name in candidate_outputs]
    menu_candidate['image_readback_sha256']={name:sha(image/'usr/lib'/name) for name in candidate_outputs}
    menu_candidate['image_modes']={name:oct((image/'usr/lib'/name).stat().st_mode&0o7777) for name in candidate_outputs}
    menu_candidate['dependency_checks']=menu_dependency_checks
archive=out/'capture-id-test.cpio'
archive_filter = ''
if args.menu_candidate in ('candidate-v10-fresh-stock-fnq-r5','candidate-fn-source-port-01','candidate-fn-source-port-20','candidate-fn-source-port-19','candidate-fn-source-port-18','candidate-fn-source-port-17','candidate-fn-source-port-16','candidate-fn-source-port-15','candidate-fn-source-port-14','candidate-fn-source-port-13','candidate-fn-source-port-12','candidate-fn-source-port-11','candidate-fn-source-port-10','candidate-fn-source-port-09','candidate-fn-source-port-08','candidate-fn-source-port-07','candidate-fn-source-port-06','candidate-fn-source-port-05','candidate-fn-source-port-04','candidate-fn-source-port-03','candidate-fn-source-port-02'):
    # The guest has no NIC. Its unused packet sniffer otherwise consumes
    # memory twice while the kernel expands this uncompressed initramfs.
    if 'tcpdump' in (image / 'init').read_text():
        raise ValueError('Test init requires the capture utility')
    archive_filter = ' ! -path ./usr/sbin/tcpdump'
    menu_candidate['archive_omissions'] = ['/usr/sbin/tcpdump']
with archive.open('wb') as stream:
    subprocess.run(['fakeroot','-i',str(state),'--',
      'bash','-o','pipefail','-c','cd "$1" && find .'+archive_filter+' -print0 | cpio --null -o -H newc --quiet --owner=0:0',
      'bash',str(image)],stdout=stream,check=True)
device_checks=check(root/'work/ui.cpio',archive)
(out/'device-checks.json').write_text(json.dumps(device_checks,indent=2)+'\n')
qemu=delivery/'build-memory-02/qemu-system-arm.test-memory'
expected=json.loads((qemu.parent/'build-result.json').read_text())['test_binary_sha256']
if sha(qemu)!=expected:raise RuntimeError('QEMU fixture differs')
launch=delivery/'start-test-backend.sh'
launch.write_text(('''#!/bin/sh
set -eu
export A7M3_TEST_CAPTURE_TABLE=1
exec /delivery/test-backend/build-memory-02/qemu-system-arm.test-memory \\
 -M a7m3 -cpu cortex-a9 -smp 1 -m 1024 \\
 -kernel /project/work/kbuild-ui/arch/arm/boot/Image \\
 -initrd TEST_ARCHIVE_PATH \\
 -append 'console=ttyAM0,115200n8 cfg.uart=1 amba2.console=1 mem=1G@0 memrsv=0x1A5E000@0x02E68000 memrsv=512M@0x20000000:uc rdinit=/init loglevel=8 a7m3_capture_id_test=1' \\
 -display none -serial stdio -monitor none -no-reboot "$@"
''').replace('TEST_ARCHIVE_PATH',str(archive)))
if args.virtual_sd_card:
    launch_text=launch.read_text().replace('/project/work/kbuild-ui/arch/arm/boot/Image',str(kernel))
    if args.dual_sd:
        launch_text = launch_text.replace(str(qemu),str(dual_qemu))
        qemu = dual_qemu
        drives = f' -drive if=sd,index=0,file={card},format=raw -drive if=sd,index=1,file={card1},format=raw'
    else:
        drives = f' -drive if=none,id=a7sd0,file={card},format=raw -device sd-card,drive=a7sd0'
    launch_text=launch_text.replace(' -display none -serial stdio', drives+' -nic none -display none -serial stdio')
    launch.write_text(launch_text)
launch.chmod(0o755)
archived_launch = out / 'start-test-backend.sh'
archived_launch.write_bytes(launch.read_bytes())
archived_launch.chmod(0o755)
camera=(root/'scripts/camera.py').read_text()
a='ROOT = Path(__file__).resolve().parents[1]'
b="str(ROOT / 'start-a7m3-ui.sh')"
if camera.count(a)!=1 or camera.count(b)!=1:raise RuntimeError('Camera adapter anchor differs')
init_anchor = 'def __init__(self, closing=None, gdb=False):'
if camera.count(init_anchor) != 1:
    raise RuntimeError('Camera constructor differs')
camera = camera.replace(init_anchor, "def __init__(self, closing=None, gdb=False, *, launcher='/delivery/test-backend/start-test-backend.sh'):")
camera=camera.replace(a,"ROOT = Path('/project')").replace(b,"str(launcher)")
monitor_anchor = "                    line = raw.decode('utf-8', errors='replace').strip()"
if camera.count(monitor_anchor) != 1:
    raise RuntimeError('UART reader anchor differs')
camera = camera.replace(monitor_anchor, monitor_anchor + """
                    if line == "Entering exception monitor.":
                        self.frames.put(RuntimeError("Guest entered the exception monitor; see serial.log"))
                        continue""")
snapshot_anchor="        self.connect()\n        self.call('stop')"
if camera.count(snapshot_anchor)!=1:raise RuntimeError('Snapshot coordination anchor differs')
camera=camera.replace(snapshot_anchor,"        self.connect()\n        before_stop = getattr(self, 'before_snapshot_stop', None)\n        if before_stop is not None:\n            before_stop()\n        self.call('stop')")
(delivery/'camera_test_backend.py').write_text(camera)
report={'scope':'Isolated PC synthetic empty-table map/access service; no real CP/capture fidelity claim',
        'pc_shutter_audio': shutter_audio,
        'camera_pin_service':args.camera_pin_service,'pin_connect':args.pin_connect,'tcub_getpin':args.tcub_getpin,'effect_service':args.effect_service,'effect_record_only_probe':args.effect_probe,'vdf_record_only_probe':args.vdf_probe,
        'tcub_record_only_probe':args.tcub_probe,
        'tcub_synthetic_regene_empty':args.tcub_regene_empty,
        'tcub_synthetic_regene_format3':args.tcub_regene_format3,
        'vdf_request_limit':args.vdf_request_limit,
        'vdf_synthetic_face_frame':args.vdf_face_frame,
        'vdf_synthetic_panel_state':args.vdf_service,
        'vdf_synthetic_panel_aspect':args.vdf_aspect,
        'dmm_record_only_probe':args.dmm_probe,
        'ordinary_touch_operation_on':args.touch_operation,
        'upm_boot_query_words':upm_words,
        'pc_native_stack_kib':args.native_stack_kib,
        'mic_synthetic_audio_capabilities_absent':args.mic_query_absent_audio,
        'vdf_synthetic_black_frame':'full640x480' if args.vdf_black_frame and args.vdf_service else None,
        'vdf_synthetic_focus_drawing':('pending-frame' if args.vdf_focus_pending_frame else ('idle-stop-only' if args.vdf_focus_idle_stop else None)),
        'output':str(out),'archive_sha256':sha(archive),'backend_sha256':sha(binary),
        'qemu_sha256':sha(qemu),'libraries':pins,'stock_library_pins':pins,
        'image_library_sha256':{name:sha(image/'usr/lib'/name) for name in sorted(set(pins)|set(candidate_outputs if menu_candidate else ()))},
        'menu_candidate':menu_candidate,'profile_sha256':sha(profile),'device_checks':device_checks,
        'stock_profiles_unchanged':all(sha(source/'setting'/n)==baseline for n in ('Backup.bin','Backup.bak')),
        'stock_libraries_unchanged':all(sha(source/'usr/lib'/n)==h for n,h in pins.items())}
report['pc_observer']={'override':str(observer) if args.observer else None,
    'image_sha256':sha(image/'usr/lib/libuiobserve.so'),'baseline_sha256':observer_baseline,
    'baseline_unchanged':sha(source/'usr/lib/libuiobserve.so')==observer_baseline}
report['guest_executable_checks']=guest_executable_checks
report['storage_control_probe_enotty_only']=args.storage_control_probe
report['storage_mount_basic']=args.storage_mount_basic
report['storage_card_info']=args.storage_card_info
report['release_lock_service']=args.release_lock_service
if args.release_lock_service:report['release_lock_service_sha256']=sha(delivery/'release-lock-test-service')
report['ee_service']=args.ee_service
if args.ee_service:report['ee_service_sha256']=sha(delivery/'ee-test-service')
report['mcmnd_record_only_probe']=args.mcmnd_probe
report['mcmnd_service']=args.mcmnd_service
report['mcmnd_device_id']=args.mcmnd_device_id
if args.mcmnd_service:report['mcmnd_service_sha256']=sha(delivery/'mcmnd-test-service')
if args.mcmnd_probe:report['mcmnd_probe_sha256']=sha(delivery/'mcmnd-request-probe')
report['storage_control_fixture']=args.storage_control_fixture
if args.storage_observe:report['pc_storage_observer_sha256']=sha(delivery/'libpcstorageobserve.so')
report['pc_kernel_vmlinux']='/project/work/kbuild-sd-01/vmlinux' if args.virtual_sd_card else '/project/work/kbuild-ui/vmlinux'
if args.virtual_sd_card:report['virtual_sd_card']={'path':str(card),'kernel_sha256':sha(kernel),'slot':args.virtual_sd_slot,'raw_aliases':['/dev/mmc'+args.virtual_sd_slot,'/dev/mmc'+args.virtual_sd_slot+'a'],'original_AP_card_ready_verified':False}
if args.dual_sd:
    report['mcmnd_service']=service_option
    report['mcmnd_device_ids']={'1':0x102,'2':0x101}
    report['pc_kernel_vmlinux']=str(dual_debug)
    report['virtual_sd_cards']={
        '1':{'path':str(card1),'bytes':card1.stat().st_size,'filesystem':'FAT16' if args.slot1_fat16 else 'FAT32','raw':'/dev/mmcb','partition':'/dev/mmcba','drive_index':1},
        '2':{'path':str(card),'bytes':card.stat().st_size,'raw':'/dev/mmca','partition':'/dev/mmcaa','drive_index':0}}
    report['dual_sd_qemu']={'path':str(qemu),'sha256':sha(qemu)}
if args.vdf_service:
    report['vdf_service_sha256']=sha(image/'usr/bin/a7-vdf-test')
    report['vdf_service_source_sha256']=sha(delivery/'vdf_test_service.c')
    report['vdf_completion_contract_sha256']=sha(delivery/'vdf_completion_contract.h')
    report['vdf_yuv_layout_source_sha256']=sha(delivery/'vdf_yuv_layout.h')
if upm_words is not None:
    report['upm_boot_service_sha256']=sha(upm_service)
    report['upm_boot_source_sha256']=sha(delivery/'upm_boot_service.c')
    report['upm_boot_contract_sha256']=sha(delivery/'upm_boot_query.h')
if args.mic_query_absent_audio:
    report['mic_query_binary_sha256']=sha(mic_service)
    report['mic_query_source_sha256']=sha(delivery/'mic_query_service.c')
    report['mic_query_fixture_sha256']=sha(delivery/'mic_query_fixture.h')
if args.tcub_regene_empty or args.tcub_regene_format3:
    report['tcub_service_sha256']=sha(tcub_service)
    report['tcub_source_sha256']=sha(delivery/'tcub_test_service.c')
    report['tcub_fixture_sha256']=sha(delivery/('tcub_format3_fixture.h' if args.tcub_regene_format3 else 'tcub_regene_fixture.h'))
if args.dmm_probe:
    report['dmm_probe_sha256']=sha(image/'usr/bin/a7-dmm-request-probe')
    report['dmm_probe_source_sha256']=sha(delivery/'dmm_request_probe.c')
(delivery/'image-result.json').write_text(json.dumps(report,indent=2)+'\n')
(out/'image-result.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report,indent=2))







