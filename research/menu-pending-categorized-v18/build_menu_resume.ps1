param([string]$OutputDirectory, [switch]$SymbolAudit)

$ErrorActionPreference = 'Stop'
$zig = (Get-Command zig -ErrorAction Stop).Source
$stock = $env:A7M3_STOCK_UI_LIB_DIR
if (!$stock) {throw 'Set A7M3_STOCK_UI_LIB_DIR'}
$stockHashes = @{
    'libObj.so' = '1117453A969C9DEDEB9BF6B006514FD9C2644A79085590A797189DF109D64D23'
    'CautionConfig.so' = '0B9F2B855C032FC36CC83386A1FE706A8B59042E52702035A7D1A293B4E9F8A0'
    'viewUnified2.so' = 'F561A1E5FA0D10D55727DD4A10CED97C9613B698A40B489FF9317634485E5129'
}
foreach ($name in $stockHashes.Keys) {
    if ((Get-FileHash -LiteralPath (Join-Path $stock $name)).Hash -cne $stockHashes[$name]) {
        throw "Stock 4.04 hash mismatch for $name"
    }
}
$libgcc = $env:A7M3_STOCK_LIBGCC
if (!$libgcc) {throw 'Set A7M3_STOCK_LIBGCC to your extracted libgcc_s.so.1'}
if ((Get-Item -LiteralPath $libgcc).Length -ne 252937 -or
    (Get-FileHash -LiteralPath $libgcc -Algorithm SHA256).Hash -cne '8AB22D639F46C7ED5B3639311011AF2883E74D42233A9FDBA09D24AC26D77A58') {
    throw 'Stock libgcc does not match the exact ARM 4.04 input'
}
$relocationScript = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../native-pointer-runtime-v48/relocs-adjacent.ld')).Path
$outDir = if ([string]::IsNullOrWhiteSpace($OutputDirectory)) {
    Join-Path $PSScriptRoot 'out'
} else {
    [IO.Path]::GetFullPath($OutputDirectory)
}
$out = Join-Path $outDir 'libmenu_receiver404.so'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$sources = @(
    'receiver\receiver.c', 'receiver\menu_swipe.c', 'mode\mode.c',
    'mode\popup_glue.c', 'mode\mouse_position.c', 'mode\freestanding_memory.c',
    'popup\popup_adapter.c', 'popup\popup_mode_normalizer.c',
    'receiver\menu_event.c', 'receiver\stock_widget.c', 'receiver\menu_tap.c',
    'receiver\header_adapter.c'
) | ForEach-Object { Join-Path $PSScriptRoot $_ }

$flags = @(
    'cc', '-target', 'thumb-linux-gnueabi', '-mcpu=cortex_a9', '-mfpu=vfpv3',
    '-mfloat-abi=softfp', '-std=c11', '-Wall', '-Wextra', '-Werror',
    '-Wconversion', '-Wshadow', '-Wstrict-prototypes', '-Oz',
    '-Ireceiver', '-Ipopup', '-ffreestanding', '-fPIC', '-fomit-frame-pointer',
    '-fno-stack-protector', '-fexceptions', '-funwind-tables',
    '-fasynchronous-unwind-tables', '-fvisibility=hidden',
    '-nostdlib', '-shared'
) + $sources + @(
    '-Wl,--no-as-needed', '-Wl,-z,now', '-Wl,-soname,libmenu_receiver404.so',
    "-Wl,-T,$relocationScript",
    '-Wl,--allow-shlib-undefined', (Join-Path $stock 'libObj.so'),
    (Join-Path $stock 'CautionConfig.so'), (Join-Path $stock 'viewUnified2.so'), $libgcc,
    '-o', $out
)
if ($SymbolAudit) { $flags += '-g' }

Push-Location $PSScriptRoot
try {
    & $zig @flags
    if ($LASTEXITCODE) { throw "ARM receiver v2 link failed: $LASTEXITCODE" }
}
finally { Pop-Location }

$hash = Get-FileHash -LiteralPath $out -Algorithm SHA256
[pscustomobject]@{
    output = $out
    bytes = (Get-Item -LiteralPath $out).Length
    sha256 = $hash.Hash.ToLowerInvariant()
    binary_postprocessing = $false
} | ConvertTo-Json -Compress
