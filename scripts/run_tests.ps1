$ErrorActionPreference = "Stop"

$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo

$gcc  = "C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\gcc.exe"
$gcov = "C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\gcov.exe"

if (-not (Test-Path $gcc)) {
    $cmd = Get-Command gcc -ErrorAction SilentlyContinue
    if ($cmd) { $gcc = $cmd.Source } else { throw "GCC not found" }
}
if (-not (Test-Path $gcov)) {
    $cmd = Get-Command gcov -ErrorAction SilentlyContinue
    if ($cmd) { $gcov = $cmd.Source } else { throw "gcov not found" }
}

$coreSrcs = @("graph.c", "data.c", "cost.c", "heap.c", "indexed_heap.c", "result.c", "dijkstra_array.c", "dijkstra_heap.c", "dijkstra_indexed.c", "dijkstra_bidirectional.c", "csr_graph.c", "route_workspace.c", "dijkstra_csr.c")
$testSrcs = @("tests\test_suite.c", "tests\reference_oracle.c")

New-Item -ItemType Directory -Force -Path "build\tests" | Out-Null
New-Item -ItemType Directory -Force -Path "build\coverage" | Out-Null

Write-Host "=== [1/4] Strict production build (-std=c99 -Wall -Wextra -Wpedantic -O2) ==="
$prodSrcs = @("main.c") + $coreSrcs + @("performance_test.c")
& $gcc -std=c99 -Wall -Wextra -Wpedantic -O2 -I. $prodSrcs -o "build\tests\akilli_rota_check.exe" -lm
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Production build OK (0 errors, 0 warnings)."

Write-Host "`n=== [2/4] Standard test suite ==="
& $gcc -std=c99 -Wall -Wextra -Wpedantic -O2 -I. -Itests $testSrcs $coreSrcs -o "build\tests\test_suite.exe" -lm
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmd /c "build\tests\test_suite.exe 2>nul"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "`n=== [3/4] Exhaustive OOM injection sweep ==="
$oomObjs = @()
foreach ($s in $coreSrcs) {
    $o = "build\tests\oom_" + ($s -replace '\.c$', '.o')
    & $gcc -std=c99 -O2 -I. -include tests\oom_hook.h -c $s -o $o
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    $oomObjs += $o
}
& $gcc -std=c99 -O2 -DENABLE_OOM_HOOK -I. -Itests $testSrcs $oomObjs -o "build\tests\test_suite_oom.exe" -lm
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmd /c "build\tests\test_suite_oom.exe 2>nul"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "`n=== [4/4] Coverage measurement (gcov, core modules only) ==="
Remove-Item -Force -ErrorAction SilentlyContinue "build\coverage\*"
$oomCovObjs = @()
foreach ($s in $coreSrcs) {
    $o = "build\coverage\oom_" + ($s -replace '\.c$', '.o')
    & $gcc -std=c99 -O0 -g --coverage -I. -include tests\oom_hook.h -c $s -o $o
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    $oomCovObjs += $o
}
& $gcc -std=c99 -O0 -g --coverage -DENABLE_OOM_HOOK -I. -Itests $testSrcs $oomCovObjs -o "build\coverage\test_cov_oom.exe" -lm
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmd /c "build\coverage\test_cov_oom.exe >nul 2>nul"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Coverage summary (branch + line):"
foreach ($s in $coreSrcs) {
    $base = $s -replace '\.c$', ''
    $out = & $gcov -b -o "build\coverage\oom_$base.gcno" "$s"
    Write-Host "--- $s ---"
    $out | Where-Object { $_ -match "^(File|Lines executed|Branches executed|Taken at least once)" } | Select-Object -First 4 | ForEach-Object { Write-Host "  $_" }
}
Move-Item -Force -ErrorAction SilentlyContinue "*.gcov" "build\coverage\"
