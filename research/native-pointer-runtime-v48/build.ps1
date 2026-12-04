[CmdletBinding()]
param([switch]$AllowPublish)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=$PSScriptRoot
$zig=(Get-Command zig -ErrorAction Stop).Source
$out=Join-Path $root 'out'
$linker=(Resolve-Path -LiteralPath (Join-Path $root 'relocs-adjacent.ld')).Path
$stock=$env:A7M3_STOCK_LIBGCC_DIR
if (!$stock) {throw 'Set A7M3_STOCK_LIBGCC_DIR to your extracted 4.04 libgcc directory'}
$libgcc=Join-Path $stock 'libgcc_s.so.1'
if((Get-Item -LiteralPath $libgcc).Length -ne 252937 -or
   (Get-FileHash -LiteralPath $libgcc -Algorithm SHA256).Hash.ToLowerInvariant() -ne '8ab22d639f46c7ed5b3639311011af2883e74d42233a9fdba09d24ac26d77a58') {throw 'Exact stock libgcc mismatch'}
New-Item -ItemType Directory -Force $out | Out-Null
$flags=@('-target','arm-linux-gnueabi','-mcpu=cortex_a9','-mthumb',
  '-fomit-frame-pointer','-fexceptions','-funwind-tables','-fasynchronous-unwind-tables',
  '-ffreestanding','-fno-builtin','-fvisibility=hidden','-std=c11',
  '-Wall','-Wextra','-Werror','-O2','-fPIC')
if($AllowPublish){$flags+='-DA7_POINTER_V8_ALLOW_PUBLISH'}
$suffix=if($AllowPublish){'gated'}else{'default'}
Push-Location $root
try {
 foreach($source in @('resident_v8','native_detail_input','detail_poll_bridge','menu_refresh_bridge','owner_binding','maps_guard')) {
  & $zig cc @flags -c "$source.c" -o "out/$source-$suffix.o"
  if($LASTEXITCODE){throw "ARM compile failed: $source"}
 }
 foreach($source in @('native_detail_syscall','slot_router')) {
  & $zig cc -target arm-linux-gnueabi -mcpu=cortex_a9 -mthumb -fPIC -c "$source.S" -o "out/$source-$suffix.o"
  if($LASTEXITCODE){throw "ARM assembly failed: $source"}
 }
 $objects=@('resident_v8','native_detail_input','detail_poll_bridge','menu_refresh_bridge','owner_binding','maps_guard','native_detail_syscall','slot_router') | ForEach-Object {"out/$_-$suffix.o"}
 $artifact="out/liba7native_pointer_v48-$suffix.so"
 & $zig cc -target arm-linux-gnueabi -mcpu=cortex_a9 -mthumb -shared -nostdlib '-Wl,--hash-style=sysv' "-Wl,-T,$linker" '-Wl,-soname,liba7native_pointer_v48.so' @objects $libgcc -o $artifact
 if($LASTEXITCODE){throw 'ARM link failed'}
 Write-Output ("$suffix bytes={0} sha256={1}" -f (Get-Item -LiteralPath $artifact).Length,(Get-FileHash -LiteralPath $artifact -Algorithm SHA256).Hash.ToLowerInvariant())
} finally {Pop-Location}






