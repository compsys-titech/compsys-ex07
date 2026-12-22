param([string]$Target = 'help')
# Windows PowerShell 5.1+, native MinGW-w64 GCC; no sh/awk/MSYS dependency.
Set-StrictMode -Version 2
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if ($Target -eq 'help') {
    Write-Output @'
Exercise 7 | Native C17 five-instruction processor
make help check examples all clean
make test-a test-b test test-student
make example-fetch example-decode example-step example-run
examples: supplied components; all: build every entry point and check components
A: PC and control; B: step/run (requires A); student cases: A+B
CC is one host compiler path. CFLAGS defaults to -O0 -g.
'@
    exit 0
}
$targets = @('check','examples','all','test-a','test-b','test','example-fetch','example-decode','example-step','example-run','test-student','clean')
if ($targets -notcontains $Target) { Write-Output '[ENV] unknown target'; exit 2 }
function Assert-RealDirectory([string]$Path) {
    if (Test-Path -LiteralPath $Path) {
        $item = Get-Item -LiteralPath $Path -Force
        if (-not $item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "[ENV] refusing non-directory or reparse point: $Path"
        }
    }
}
try { Assert-RealDirectory 'build' } catch { Write-Output $_; exit 2 }
if (-not (Test-Path -LiteralPath 'build')) { [void](New-Item -ItemType Directory -Path 'build') }
if ($Target -eq 'clean') {
    $items = @(Get-ChildItem -LiteralPath 'build' -Force | Where-Object { $_.Name -like 'run-*' })
    try {
        foreach ($item in $items) {
            Assert-RealDirectory $item.FullName
            $links = @(Get-ChildItem -LiteralPath $item.FullName -Force -Recurse |
                Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint })
            if ($links.Count) { throw '[ENV] refusing reparse point inside build' }
        }
        foreach ($item in $items) { Remove-Item -LiteralPath $item.FullName -Force -Recurse }
    } catch { Write-Output $_; exit 2 }
    Write-Output '[PASS] clean (student files and build/.gitkeep retained)'
    exit 0
}
$run = 'build/run-' + [Guid]::NewGuid().ToString('N')
[void](New-Item -ItemType Directory -Path $run)
Write-Output "LOGDIR=$run"
function Read-Limit([string]$Name, [int]$Default, [int]$Minimum) {
    $value = [Environment]::GetEnvironmentVariable($Name)
    if ([string]::IsNullOrEmpty($value)) { return $Default }
    $number = 0
    if (-not [int]::TryParse($value,[ref]$number) -or $number -lt $Minimum) {
        throw "[ENV] invalid $Name"
    }
    return $number
}
try {
    $buildSeconds = Read-Limit 'EX07_BUILD_TIMEOUT' 120 1
    $seconds = Read-Limit 'EX07_RUN_TIMEOUT' 20 1
    $limit = Read-Limit 'EX07_OUTPUT_LIMIT' 1048576 1024
    $compiler = $env:CC
    if ([string]::IsNullOrWhiteSpace($compiler)) { $compiler = 'gcc' }
    $resolved = Get-Command -Name $compiler -CommandType Application -ErrorAction Stop
    $ccPath = $resolved.Source
    $env:PATH = (Split-Path -Parent $ccPath) + ';' + $env:PATH
} catch { Write-Output "[ENV] CC/limits invalid; no fallback: $_"; exit 2 }
$cflags = if ([string]::IsNullOrWhiteSpace($env:CFLAGS)) { @('-O0','-g') } else { @($env:CFLAGS -split '\s+' | Where-Object { $_ }) }
$ldflags = if ([string]::IsNullOrWhiteSpace($env:LDFLAGS)) { @() } else { @($env:LDFLAGS -split '\s+' | Where-Object { $_ }) }
@("CC=$ccPath","CFLAGS=$($cflags -join ' ')","LDFLAGS=$($ldflags -join ' ')") |
    Set-Content -LiteralPath "$run/config.txt" -Encoding UTF8
function Quote-Argument([string]$Value) {
    return '"' + [regex]::Replace([regex]::Replace($Value,'(\\*)"','$1$1\"'),'(\\+)$','$1$1') + '"'
}
function Stop-OwnedTree([int]$ParentId) {
    $children = @(Get-CimInstance Win32_Process -Filter "ParentProcessId=$ParentId" -ErrorAction SilentlyContinue)
    foreach ($child in $children) { Stop-OwnedTree ([int]$child.ProcessId) }
    Stop-Process -Id $ParentId -Force -ErrorAction SilentlyContinue
}
$guard = "$run/guard.exe"
$bootstrapArgs = @('-std=c17','-Wall','-Wextra','-Wpedantic','tools/guard.c','-lshell32','-o',$guard)
# Keep the process handle from Start through ExitCode. On Windows PowerShell
# 5.1, Start-Process -PassThru with redirection can lose it before the wait.
$bootstrap = New-Object System.Diagnostics.Process
$started = $false
$outFile = $errFile = $null
try {
    $bootstrap.StartInfo.FileName = $ccPath
    $bootstrap.StartInfo.WorkingDirectory = (Get-Location).Path
    $bootstrap.StartInfo.Arguments = ($bootstrapArgs | ForEach-Object { Quote-Argument $_ }) -join ' '
    $bootstrap.StartInfo.UseShellExecute = $false
    $bootstrap.StartInfo.RedirectStandardOutput = $true
    $bootstrap.StartInfo.RedirectStandardError = $true
    $outFile = [IO.File]::Create((Join-Path (Get-Location) "$run/bootstrap.stdout"))
    $errFile = [IO.File]::Create((Join-Path (Get-Location) "$run/bootstrap.stderr"))
    $started = $bootstrap.Start()
    if (-not $started) { throw '[ENV] cannot start compiler' }
    $outTask = $bootstrap.StandardOutput.BaseStream.CopyToAsync($outFile)
    $errTask = $bootstrap.StandardError.BaseStream.CopyToAsync($errFile)
    "pid=$($bootstrap.Id)" | Set-Content "$run/bootstrap.meta"
    $timedOut = -not $bootstrap.WaitForExit($buildSeconds * 1000)
    if ($timedOut) { Stop-OwnedTree $bootstrap.Id }
    $bootstrap.WaitForExit()
    "raw_exit=$($bootstrap.ExitCode)" | Add-Content "$run/bootstrap.meta"
    [void]$outTask.GetAwaiter().GetResult()
    [void]$errTask.GetAwaiter().GetResult()
    $outFile.Dispose()
    $errFile.Dispose()
    if ($timedOut) { throw '[ENV] compiler bootstrap timeout' }
    if ($bootstrap.ExitCode -ne 0) { throw '[ENV] cannot build native monitor; check compiler' }
} catch {
    Write-Output $_
    if ($null -ne $errFile) { $errFile.Dispose(); Get-Content "$run/bootstrap.stderr" }
    exit 2
} finally {
    if ($started -and -not $bootstrap.HasExited) { Stop-OwnedTree $bootstrap.Id; $bootstrap.WaitForExit() }
    $bootstrap.Dispose()
    if ($null -ne $outFile) { $outFile.Dispose() }
    if ($null -ne $errFile) { $errFile.Dispose() }
}
$script:serial = 0
$script:childRC = 0
function Invoke-Monitored([string]$Label,[string]$Completion,[int]$Duration,[string[]]$Command,[string]$SaveStdout = '') {
    $script:serial++
    $prefix = '{0}/{1:D3}-{2}' -f $run,$script:serial,$Label
    try {
        & $guard run "$Duration" "$limit" $prefix $Completion @Command
        $script:childRC = $LASTEXITCODE
    } catch { Write-Output "[RUNTIME] cannot execute native monitor: $_"; $script:childRC = 7 }
    if (Test-Path "$prefix.stdout") {
        # Console.Write bypasses the pipeline. Preserve the exact child bytes.
        if ($SaveStdout) { Copy-Item -LiteralPath "$prefix.stdout" -Destination $SaveStdout }
        [Console]::Write([IO.File]::ReadAllText((Join-Path (Get-Location) "$prefix.stdout")))
    }
    if (Test-Path "$prefix.stderr") { [Console]::Error.Write([IO.File]::ReadAllText((Join-Path (Get-Location) "$prefix.stderr"))) }
}
function Build-Program([string]$Label,[string]$Output,[string[]]$Sources) {
    $command = @($ccPath,'-std=c17','-Wall','-Wextra','-Wpedantic') + $cflags +
               @('-Iinclude','-Itests') + $Sources + $ldflags + @('-o',$Output)
    Invoke-Monitored "build-$Label" '-' $buildSeconds $command
    if ($script:childRC -ne 0) { Write-Output "[BUILD] $Label compilation/link failed"; $script:childRC = 4 }
}
Invoke-Monitored 'compiler-version' '-' $buildSeconds @($ccPath,'--version') "$run/compiler.txt"
if ($script:childRC -ne 0) { Write-Output '[ENV] compiler version query failed'; exit 2 }
Invoke-Monitored 'compiler-target' '-' $buildSeconds @($ccPath,'-dumpmachine') "$run/target.txt"
if ($script:childRC -ne 0) { Write-Output '[ENV] compiler target query failed'; exit 2 }
Build-Program 'probe' "$run/probe.exe" @('tools/probe.c')
if ($script:childRC -ne 0) { Write-Output '[ENV] native C17 probe did not build'; exit 2 }
Invoke-Monitored 'check' 'check' $seconds @("$run/probe.exe")
if ($script:childRC -ne 0) { Write-Output '[ENV] generated C17 executable did not run correctly'; exit 2 }
if ($Target -eq 'check') { exit 0 }
$sourcePreference = $ErrorActionPreference
$ErrorActionPreference = 'Continue'
& $guard source 1> "$run/source.stdout" 2> "$run/source.stderr"
$sourceRC = $LASTEXITCODE
$ErrorActionPreference = $sourcePreference
Get-Content "$run/source.stdout"
Get-Content "$run/source.stderr"
if ($sourceRC -ne 0) { exit 8 }
$sources = @('src/word.c','src/gates.c','src/mux.c','src/adder.c','src/alu.c','src/register_support.c','src/memory_support.c','src/registers.c','src/memory.c','src/processor_support.c','tasks/control_task.c','tasks/processor_task.c','tests/checks.c','tests/parts.c','tests/control.c','tests/processor.c','tests/student_cases.c','tests/main.c','examples/observe.c')
if ($Target -in @('all','examples')) {
    Build-Program 'parts' "$run/parts.exe" @('src/word.c','src/gates.c','src/mux.c','src/adder.c','src/alu.c','src/register_support.c','src/memory_support.c','src/registers.c','src/memory.c','src/processor_support.c','tests/checks.c','tests/parts.c','examples/parts_demo.c')
    if ($script:childRC -ne 0) { exit 4 }
    Invoke-Monitored 'parts' 'parts' $seconds @("$run/parts.exe")
    if ($script:childRC -ne 0 -or $Target -eq 'examples') { exit $script:childRC }
}
Build-Program 'exercise' "$run/exercise.exe" $sources
if ($script:childRC -ne 0) { exit 4 }
if ($Target -eq 'all') { Write-Output '[PASS] built all entry points'; exit 0 }
function Run-Group([string]$Name) {
    Invoke-Monitored $Name $Name $seconds @("$run/exercise.exe",$Name)
}
Run-Group 'parts'
if ($script:childRC -ne 0) { exit $script:childRC }
if ($Target -in @('example-fetch','example-decode')) { Run-Group $Target; exit $script:childRC }
Run-Group 'control'
$aRC = $script:childRC
Write-Output "SUMMARY A control=$aRC"
if ($Target -eq 'test-a') { exit $aRC }
if ($aRC -ne 0) { Write-Output "[DEPENDENCY] B skipped: A control=$aRC; cases=0"; exit 9 }
if ($Target -in @('example-step','example-run')) { Run-Group $Target; exit $script:childRC }
Run-Group 'processor'
$bRC = $script:childRC
if ($bRC -eq 0) {
    foreach ($k in @('below','align','above','next')) {
        switch ($k) {
            'below' { $id='ADDR_BELOW'; $addr='003ffffc' }
            'align' { $id='ADDR_ALIGN'; $addr='00400002' }
            default { $id='ADDR_ABOVE'; $addr='00401000' }
        }
        Invoke-Monitored "E-fetch-$k" "error/10/$id/InstMemory/$addr/00400000" $seconds @("$run/exercise.exe",'error','fetch',$k)
        if ($script:childRC -ne 0) { $bRC=$script:childRC }
    }
}
Write-Output "SUMMARY B processor=$bRC"
if ($Target -eq 'test-b') { exit $bRC }
if ($bRC -ne 0) {
    if ($Target -eq 'test-student') { Write-Output "[DEPENDENCY] student cases skipped: B processor=$bRC" }
    exit 9
}
if ($Target -eq 'test-student') { Run-Group 'student'; if ($script:childRC -ne 0) { exit $script:childRC } }
Write-Output "[PASS] $Target completed"
exit 0
