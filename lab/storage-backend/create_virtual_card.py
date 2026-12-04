"""Create only a new project-local file-backed SD card, never a host device."""
from pathlib import Path
import hashlib,json,subprocess
out=Path('/project/work/virtual-card-01');out.mkdir(exist_ok=False)
card=out/'card.img';size=512*1024*1024
with card.open('xb') as stream:stream.truncate(size)
subprocess.run(['sfdisk','--no-reread',str(card)],input='label: dos\nunit: sectors\n\nstart=2048, size=1046528, type=c\n',text=True,check=True,stdout=subprocess.PIPE)
subprocess.run(['mkfs.fat','--invariant','-F','32','-S','512','-s','8','-h','2048','-n','A7TEST','--offset=2048',str(card)],check=True)
image=str(card)+'@@1048576'
subprocess.run(['mmd','-i',image,'::/DCIM','::/DCIM/100MSDCF','::/PRIVATE'],check=True)
marker=out/'PC_TEST.TXT';marker.write_text('A7M3 PC-only virtual SD test card. No physical media.\n')
subprocess.run(['mcopy','-i',image,str(marker),'::/PC_TEST.TXT'],check=True)
readback=subprocess.run(['mtype','-i',image,'::/PC_TEST.TXT'],text=True,stdout=subprocess.PIPE,check=True).stdout
if readback!=marker.read_text():raise RuntimeError('FAT host readback differs')
with card.open('rb') as stream:
    mbr=stream.read(512);stream.seek(1048576);boot=stream.read(512)
assert mbr[510:512]==boot[510:512]==b'\x55\xaa'
assert boot[82:90]==b'FAT32   '
result={'scope':'project-local image only; not yet firmware media recognition','path':str(card),'bytes':size,'partition_start':2048,'partition_sectors':1046528,'fat_type':'FAT32','sector_bytes':512,'sectors_per_cluster':8,'host_file_roundtrip':True,'initial_sha256':hashlib.file_digest(card.open('rb'),'sha256').hexdigest()}
(out/'creation.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result))
