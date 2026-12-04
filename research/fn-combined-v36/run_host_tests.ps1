$ErrorActionPreference='Stop'
$zig=(Get-Command zig -ErrorAction Stop).Source
$flags=@('-target','x86-windows-gnu','-std=c11','-Wall','-Wextra','-Werror')
Push-Location (Join-Path $PSScriptRoot 'fnq')
try {
 New-Item -ItemType Directory -Force out | Out-Null
 foreach($name in @('test_detail_gesture','test_detail_hit','test_horizontal','test_iso_model','test_scale_gesture','test_iso_limits_pointer','test_wb_pointer','test_style_pointer','test_caution_pointer','test_mymenu_pointer')) {
  & $zig cc @flags "$name.c" -o "out/$name.exe"
  if($LASTEXITCODE){throw "Build failed: $name"}
  & "./out/$name.exe"
  if($LASTEXITCODE){throw "Test failed: $name"}
  "PASS $name"
 }
} finally {Pop-Location}
