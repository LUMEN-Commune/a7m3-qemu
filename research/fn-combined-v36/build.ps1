$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$distro = $env:A7M3_WSL_DISTRO
$lab = $env:A7M3_LAB_ROOT
$firmware = $env:A7M3_STOCK_UI_LIB_DIR
$library = $env:A7M3_STOCK_LIBGCC
if (!$firmware -or !$library) {throw 'Set A7M3_STOCK_UI_LIB_DIR and A7M3_STOCK_LIBGCC'}
$hashes = @{
    'libObj.so' = '1117453A969C9DEDEB9BF6B006514FD9C2644A79085590A797189DF109D64D23'
    'viewUnified2.so' = 'F561A1E5FA0D10D55727DD4A10CED97C9613B698A40B489FF9317634485E5129'
    'viewUnified4.so' = '5DBA5A3E036E40B7D852AF47CEF917EE2A5B11BC100B901FF51207E527B32667'
    'viewUnified6.so' = '3F2E9CE62815B1673269691D9239F11F28F9230E60AE7451AD2131B15BE22DBC'
}
foreach ($name in $hashes.Keys) {
    if ((Get-FileHash (Join-Path $firmware $name)).Hash -cne $hashes[$name]) {
        throw "Unexpected stock 4.04 hash for $name"
    }
}
if ((Get-FileHash -LiteralPath $library).Hash -cne '8AB22D639F46C7ED5B3639311011AF2883E74D42233A9FDBA09D24AC26D77A58') {
    throw 'Unexpected stock 4.04 libgcc hash'
}

function Resolve-WslPath([string]$path) {
    $result = & wsl.exe -d $distro --exec wslpath -a $path
    if ($LASTEXITCODE -or !$result) { throw "Could not resolve $path in WSL" }
    ([string]$result).Trim()
}

$zig = (Get-Command zig -ErrorAction Stop).Source
$rootWsl = Resolve-WslPath $root
$stockWsl = Resolve-WslPath (Resolve-Path -LiteralPath $firmware).Path
$strict = @('-std=c11','-Wall','-Wextra','-Werror','-Wconversion','-Wshadow','-Wstrict-prototypes')
$sources = @(
    'src/fnq_component.c', 'horizontal_belt.c', 'src/fnq_mode_manager.c',
    'vendor-src/menu-event/menu_event.c', 'vendor-src/menu-event/stock_widget.c',
    'vendor-src/menu-build/menu_tap.c', 'vendor-src/memory/freestanding_memory.c'
)
Push-Location (Join-Path $root 'fnq')
try {
    New-Item -ItemType Directory -Force -Path out, out/objects, out/stock | Out-Null
    Copy-Item -LiteralPath $library -Destination out/stock/libgcc_s.so.1 -Force
    & $zig cc -target x86-windows-gnu @strict -DFN_QUICK_HOST_TEST -I src -I vendor-src/menu-event -I vendor-src/menu-build src/fnq_component.c src/fnq_mode_manager.c vendor-src/menu-build/menu_tap.c vendor-src/memory/freestanding_memory.c tests/test_fnq_pointer.c -o out/test_fnq_pointer.exe
    if ($LASTEXITCODE) { throw 'Fn/Quick fixture build failed' }
    & './out/test_fnq_pointer.exe'
    if ($LASTEXITCODE) { throw 'Fn/Quick fixture failed' }
    & $zig cc -target x86-windows-gnu @strict -DFN_QUICK_HOST_TEST -DFNQ_TEST_NATIVE_QUEUE -I src -I vendor-src/menu-event -I vendor-src/menu-build src/fnq_component.c src/fnq_mode_manager.c vendor-src/menu-build/menu_tap.c vendor-src/memory/freestanding_memory.c tests/test_fnq_pointer.c -o out/test_fnq_queued_pointer.exe
    if ($LASTEXITCODE) { throw 'Fn queued pointer fixture build failed' }
    & './out/test_fnq_queued_pointer.exe'
    if ($LASTEXITCODE) { throw 'Fn queued pointer fixture failed' }
    & $zig cc -target x86-windows-gnu @strict -I src -I vendor-src/menu-event -I vendor-src/menu-build tests/test_execute_confirm_pointer.c vendor-src/menu-build/menu_tap.c vendor-src/memory/freestanding_memory.c -o out/test_execute_confirm_pointer.exe
    if ($LASTEXITCODE) { throw 'ExecuteConfirm pointer fixture build failed' }
    & './out/test_execute_confirm_pointer.exe'
    if ($LASTEXITCODE) { throw 'ExecuteConfirm pointer fixture failed' }
    & $zig cc -target x86-windows-gnu @strict -I src tests/test_kind_adapter.c -o out/test_kind_adapter.exe
    if ($LASTEXITCODE) { throw 'Core kind adapter fixture build failed' }
    & './out/test_kind_adapter.exe'
    if ($LASTEXITCODE) { throw 'Core kind adapter fixture failed' }
    & $zig cc -target x86-windows-gnu @strict -I src src/fnq_mode_manager.c tests/test_fnq_mode_manager.c -o out/test_fnq_mode_manager.exe
    if ($LASTEXITCODE) { throw 'Mode manager fixture build failed' }
    & './out/test_fnq_mode_manager.exe'
    if ($LASTEXITCODE) { throw 'Mode manager fixture failed' }
    foreach ($test in @('test_detail_gesture','test_detail_hit','test_horizontal','test_iso_model','test_scale_gesture','test_iso_limits_pointer','test_wb_pointer','test_style_pointer','test_caution_pointer','test_mymenu_pointer')) {
        & $zig cc -target x86-windows-gnu -std=c11 -Wall -Wextra -Werror "$test.c" -o "out/$test.exe"
        if ($LASTEXITCODE) { throw "Fixture build failed for $test" }
        & "./out/$test.exe"
        if ($LASTEXITCODE) { throw "Fixture failed for $test" }
    }
    foreach ($source in $sources) {
        $object = 'out/objects/' + [IO.Path]::GetFileNameWithoutExtension($source) + '.o'
        & $zig cc -target thumb-linux-gnueabi -mcpu=cortex_a9 @strict -Oz -I src -I vendor-src/menu-event -I vendor-src/menu-build -ffreestanding -fPIC -fomit-frame-pointer -fno-stack-protector -fexceptions -funwind-tables -fasynchronous-unwind-tables -fvisibility=hidden -c $source -o $object
        if ($LASTEXITCODE) { throw "ARM object build failed for $source" }
    }
    & wsl.exe -d $distro -u root --exec unshare --mount --propagation private -- /bin/sh "$rootWsl/link.sh" $lab "$rootWsl/fnq" $stockWsl
    if ($LASTEXITCODE) { throw 'Isolated ARM link failed' }
    Write-Output (Get-FileHash -LiteralPath out/liba7m3_fn_quick404.so)
} finally {
    Pop-Location
}
