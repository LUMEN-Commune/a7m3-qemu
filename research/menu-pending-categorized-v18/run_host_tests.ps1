$ErrorActionPreference = 'Stop'
$zig = (Get-Command zig -ErrorAction Stop).Source
$baseFlags = @('cc','-target','x86-windows-gnu','-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function')
$receiver = @('receiver/menu_swipe.c','receiver/menu_tap.c','receiver/header_adapter.c','receiver/menu_event.c')
$tests = [ordered]@{
    test_categorized_prepress = @('-DMENU_MODE_HOST_TEST','tests/test_categorized_prepress.c','mode/mode.c') + $receiver
    test_layout_group_mode = @('tests/test_layout_group_mode.c')
    test_mode = @('tests/test_mode.c')
    test_popup_calc = @('tests/test_popup_calc.c')
    test_popup_close_return = @('tests/test_popup_close_return.c')
    test_receiver = @('tests/test_receiver.c') + $receiver
    test_refresh_order = @('tests/test_refresh_order.c','../native-pointer-runtime-v48/menu_refresh_bridge.c') + $receiver
}

Push-Location $PSScriptRoot
try {
    $null = New-Item -ItemType Directory -Force -Path host
    foreach ($name in $tests.Keys) {
        $binary = Join-Path $PSScriptRoot "host/$name.exe"
        $inputs = $tests[$name]
        & $zig @baseFlags @inputs -o $binary
        if ($LASTEXITCODE -ne 0) { throw "Host build failed for $name" }
        & $binary
        if ($LASTEXITCODE -ne 0) { throw "Host fixture failed for $name" }
        "PASS $name"
    }
}
finally { Pop-Location }
