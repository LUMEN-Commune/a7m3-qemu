"""Isolated kernel build fixing QEMU MMCI board data; original tree untouched."""
from pathlib import Path
import difflib,hashlib,json,subprocess
root=Path('/project/work');src=root/'linux-kernel';copy=root/'linux-kernel-sd-01';out=root/'kbuild-sd-01'
if copy.exists() or out.exists():raise RuntimeError('Fresh isolated build paths required')
subprocess.run(['cp','-a','--reflink=auto',str(src),str(copy)],check=True)
out.mkdir();(out/'.config').write_bytes((root/'kbuild-ui/.config').read_bytes())
board=Path('arch/arm/mach-cxd900x0/cxd900x0.c');clock=Path('arch/arm/mach-cxd900x0/clock.c')
before={str(p):(copy/p).read_text() for p in (board,clock)}
s=before[str(board)]
s=s.replace('#include <linux/amba/bus.h>','#include <linux/amba/bus.h>\n#include <linux/amba/mmci.h>')
a='static struct amba_device mmci_device = {'
assert s.count(a)==1
s=s.replace(a,'''/* Explicit PC PL181 model, separate from physical camera firmware. */
static struct mmci_platform_data a7_pc_mmci_data = {
    .f_max = 24000000,
    .ocr_mask = MMC_VDD_32_33 | MMC_VDD_33_34,
    .gpio_wp = -1,
    .gpio_cd = -1,
};

'''+a)
a='\t\t.init_name = "mmci",'
assert s.count(a)==1
s=s.replace(a,a+'\n\t\t.platform_data = &a7_pc_mmci_data,')
a='\t.irq = { 41 },'
assert s.count(a)==1
s=s.replace(a,'\t.irq = { 41, 42 },')
(copy/board).write_text(s)
s=before[str(clock)]
a='static struct clk_lookup lookups[] = {'
assert s.count(a)==1
s=s.replace(a,'''/* PL181 is clocked functionally by the local QEMU model. */
static int a7_pc_mmci_enable(struct clk *clk, int enable)
{
    return 0;
}
static struct clk a7_pc_mmci_clk = {
    .name = "A7_PC_MMCICLK",
    .rate = 48000000,
    .enable = a7_pc_mmci_enable,
};

'''+a+'\n\t{ .dev_id = "mmci", .clk = &a7_pc_mmci_clk },')
(copy/clock).write_text(s)
patch=''.join(''.join(difflib.unified_diff(before[str(p)].splitlines(True),(copy/p).read_text().splitlines(True),fromfile='a/'+str(p),tofile='b/'+str(p))) for p in (board,clock))
(out/'virtual-card-board.patch').write_text(patch)
cross=str(root/'armv7-eabihf--glibc--stable-2020.08-1/bin/arm-linux-')
base=['make','-C',str(copy),'O='+str(out),'ARCH=arm','CROSS_COMPILE='+cross]
with (out/'build.log').open('wb') as log:
    subprocess.run(base+['oldnoconfig'],stdout=log,stderr=subprocess.STDOUT,check=True)
    subprocess.run(base+['-j8','Image'],stdout=log,stderr=subprocess.STDOUT,check=True)
assert all((src/p).read_text()==before[str(p)] for p in (board,clock))
result={'scope':'isolated PC kernel only','original_sources_unchanged':True,'Image':str(out/'arch/arm/boot/Image'),'sha256':hashlib.sha256((out/'arch/arm/boot/Image').read_bytes()).hexdigest()}
(out/'result.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result))
