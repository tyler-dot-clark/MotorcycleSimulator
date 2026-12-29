# Prepare one interactive UE editor for a subsequent registered MCP or EditorContext read.
# Never switch maps, change preferences, send MCP requests or close a process here.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^/Game/(?:[A-Za-z0-9_]+/)*[A-Za-z0-9_]+$')][string]$ExpectedLevel,
    [string]$EngineRoot=$env:UE59_ROOT,
    [ValidateRange(10,600)][int]$TimeoutSeconds=180
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=(Get-Item -LiteralPath "$root\MotorcycleSimulator.uproject").FullName
$map=Join-Path "$root\Content" ($ExpectedLevel.Substring(6)+'.umap')
if (!(Test-Path -LiteralPath $map -PathType Leaf)) {throw "Missing level $ExpectedLevel"}
if (!$EngineRoot) {$EngineRoot="$env:USERPROFILE\Epic Games\UE_5.9"}
function Get-InspectionProcesses {
    Get-CimInstance Win32_Process -Filter "Name LIKE 'UnrealEditor%' OR Name LIKE 'MotorcycleSimulator%' OR Name LIKE 'UnrealBuildTool%' OR Name='MSBuild.exe' OR Name='dotnet.exe' OR Name LIKE 'AutomationTool%'" |
        Where-Object {$_.Name -ne 'dotnet.exe' -or !$_.CommandLine -or $_.CommandLine -match '(?:UnrealBuildTool|AutomationTool)\.dll'}
}
function Get-InspectionListeners {
    Get-NetTCPConnection -State Listen | Where-Object LocalPort -eq 8000
}
$lock=[Threading.Mutex]::new($false,'Local\MotoSimInspectionEditor')
$held=$false
try {
    $held=$lock.WaitOne(0)
    if (!$held) {throw 'Another editor preflight is in progress.'}
    $busy=@(Get-InspectionProcesses)
    $listeners=@(Get-InspectionListeners)
    $started=$false
    if ($busy.Count) {
        $cmd=([string]$busy[0].CommandLine).Replace('/','\')
        if ($busy.Count -ne 1 -or $busy[0].Name -ne 'UnrealEditor.exe' -or
            $cmd -match '(?:^|\s)-(?:game|run=|server|unattended|playinEditor)' -or
            $cmd -notmatch ('(?:^|\s)"?'+[regex]::Escape($project)+'"?(?:\s|$)')) {
            throw 'Unreal, a ride, another checkout or a build may be active. Leave it alone.'
        }
        $editorId=$busy[0].ProcessId
    } else {
        if ($listeners.Count) {throw 'Port 8000 already in use. Do not start another server.'}
        if ((Get-Item $root).PSDrive.Free -lt 31GB) {throw 'Insufficient free space for an editor startup.'}
        $exe=Get-Item -LiteralPath "$EngineRoot\Engine\Binaries\Win64\UnrealEditor.exe"
        # Interactive window required for Unreal consent dialogs. No unattended or approval overrides.
        $process=Start-Process -FilePath $exe.FullName -WorkingDirectory $root -PassThru -ArgumentList @(
            ('"'+$project+'"'),$ExpectedLevel,'-ModelContextProtocolStartServer','-ModelContextProtocolPort=8000',
            '-NoLiveCoding','-NoSplash','-NoSound',('-abslog="'+$root+'\Saved\Logs\MotoSimInspection.log"'))
        $editorId=$process.Id
        $started=$true
        $deadline=[datetime]::UtcNow.AddSeconds($TimeoutSeconds)
        do {
            Start-Sleep -Seconds 2
            if ($process.HasExited) {throw 'Inspection editor exited during startup.'}
            $listeners=@(Get-InspectionListeners)
            $ready=$listeners.Count -and (Select-String -LiteralPath "$root\Saved\Logs\MotoSimInspection.log" -SimpleMatch '(Engine Initialization) Total time:' -Quiet -ErrorAction SilentlyContinue)
        } until ($ready -or [datetime]::UtcNow -ge $deadline)
        if (!$ready) {throw "Editor $editorId startup incomplete. Check its window and log. Do not relaunch."}
    }
    if ($listeners.Count -ne 1 -or $listeners[0].LocalAddress -ne '127.0.0.1' -or $listeners[0].OwningProcess -ne $editorId) {
        throw "Expected a single loopback MCP listener owned by editor $editorId. Leave existing sessions untouched."
    }
    $now=@(Get-InspectionProcesses)
    if ($now.Count -ne 1 -or $now[0].ProcessId -ne $editorId) {throw 'Process context changed. Recheck before inspection.'}
    [pscustomobject]@{EditorPid=$editorId;StartedHere=$started;Project=$project;ExpectedLevel=$ExpectedLevel;Status='Listener only - verify level and idle state via MCP'}
} finally {
    if ($held) {$lock.ReleaseMutex()}
    $lock.Dispose()
}
