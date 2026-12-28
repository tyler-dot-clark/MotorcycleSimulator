# Offline only. Use synthetic sources, a fake process and a private copy of the runner.
$ErrorActionPreference='Stop'
function Assert-Workflow($ok,$what) {if (!$ok) {throw "Workflow test failed: $what"}}
function Assert-Refused([scriptblock]$operation) {
    try {& $operation | Out-Null} catch {return}
    throw 'Expected refusal'
}
$tools=$PSScriptRoot
& {
    function Get-Process {return $null}
    $offline=. "$tools\EditorContext.ps1"
    Assert-Workflow ($offline.Status -eq 'Unavailable') 'offline'
    function Get-Process {return $true}
    function Get-NetTCPConnection {return [pscustomobject]@{LocalAddress='127.0.0.1';OwningProcess=123}}
    function Get-CimInstance {return [pscustomobject]@{CommandLine=$cmdLine;ProcessId=123}}
    $cmdLine='UnrealEditor.exe "C:\Wrong\MotorcycleSimulator.uproject"'
    Assert-Workflow (!(Get-MotoEditorOwner)) 'another checkout'
    $cmdLine='UnrealEditor.exe "'+(Split-Path -Parent $tools)+'\MotorcycleSimulator.uproject"'
    Assert-Workflow ((Get-MotoEditorOwner) -eq 123) 'editor PID'
    $cmdLine+=' -game'
    Assert-Workflow (!(Get-MotoEditorOwner)) 'personal ride'
    Add-Type -AssemblyName System.Net.Http
    $client=[Net.Http.HttpClient]::new()
    try {
        # Exercise real request/response parsing with an in-memory transport.
        & {
            $client=[pscustomobject]@{DefaultRequestHeaders=$client.DefaultRequestHeaders;Bad=$false}
            $client | Add-Member ScriptMethod PostAsync {
                param($address,$content)
                $packet=$content.ReadAsStringAsync().Result | ConvertFrom-Json
                $reply=[Net.Http.HttpResponseMessage]::new([Net.HttpStatusCode]::OK)
                $reply.Headers.Add('Mcp-Session-Id','fixture-id')
                $message=if ($this.Bad) {'{"id":1,"error":{"message":"denied"}}'} else {
                    '{"jsonrpc":"2.0","id":1,"result":{"serverInfo":{"name":"unreal-mcp"}}}'
                }
                $reply.Content=[Net.Http.StringContent]::new("data: $message`n`n",[Text.Encoding]::UTF8,'text/event-stream')
                [Threading.Tasks.Task]::FromResult($reply)
            }
            $hello=Send-MotoRequest initialize @{} 1
            Assert-Workflow ($hello.serverInfo.name -eq 'unreal-mcp' -and $client.DefaultRequestHeaders.Contains('Mcp-Session-Id')) 'MCP handshake'
            $client.Bad=$true
            Assert-Refused {Send-MotoRequest 'tools/call' @{} 1}
        }
        function Send-MotoRequest($Method,$Parameters,$Id) {
            switch ($Method) {
                initialize {return @{protocolVersion='2025-11-25';serverInfo=@{name='unreal-mcp'}}}
                'notifications/initialized' {return}
                'tools/list' {return @{tools=@(@{name='call_tool'},@{name='list_toolsets'})}}
                'tools/call' {
                    if ($Parameters.name -eq 'list_toolsets') {return @{content=@{text='EditorToolset.LevelToolset EditorToolset.EditorAppToolset'}}}
                    if ($Parameters.arguments.tool_name -ceq 'GetSelectedActors') {return @{content=@{text='FixtureActor'}}}
                    Assert-Workflow ($Parameters.arguments.tool_name -ceq 'GetCurrentLevel') 'read-only request'
                    return @{content=@{text=$answer}}
                }
                default {throw 'Unexpected request'}
            }
        }
        $answer='{"ReturnValue":"/Game/Maps/FlintBend"}'
        Assert-Workflow ((Read-MotoLevel).Level -ceq '/Game/Maps/FlintBend') 'native MCP level'
        $Selection=$true
        $ExpectedLevel='/Game/Maps/Roadside'
        Assert-Refused {Read-MotoLevel}
        $ExpectedLevel='/Game/Maps/FlintBend'
        Assert-Workflow ((Read-MotoLevel).Selection -ceq 'FixtureActor') 'selected actors'
        $answer='No current level'
        Assert-Refused {Read-MotoLevel}
    } finally {$client.Dispose()}
}

$parent=Join-Path (Split-Path -Parent $tools) 'Saved\WorkflowTests'
$id=[guid]::NewGuid().ToString('N')
$lab=Join-Path $parent $id
New-Item -ItemType Directory -Path $lab | Out-Null
try {
    foreach ($d in 'Tools\SaddleGap','Tools\MapC','Saved\ArtLab01\Seed\County','Saved\ArtLab01\Seed\EngineAudio',
        'Saved\Land11\Yard07','Saved\Land12\Turn','Content\County','Content\ArtLab\Batch01\Meshes',
        'Saved\Logs','Source','Binaries\Win64','Route') {
        New-Item -ItemType Directory -Path "$lab\$d" | Out-Null
    }
    foreach ($file in 'TestArtifacts.ps1','Preview.ps1','VerifyRegression.ps1','MapC\FarmPreview.ps1','MapC\FarmPreview.html') {
        Copy-Item -LiteralPath "$tools\$file" -Destination "$lab\Tools\$file"
    }
    foreach ($file in 'verify.ps1','check_render.ps1','test_render.ps1') {
        Copy-Item -LiteralPath "$tools\SaddleGap\$file" -Destination "$lab\Tools\SaddleGap"
    }
    $runner="$lab\Tools\SaddleGap\verify.ps1"
    & "$lab\Tools\SaddleGap\test_render.ps1" 6>$null
    $seed="$lab\Saved\ArtLab01\Seed"
    $wav='EngineAudio\test.wav'
    [IO.File]::WriteAllBytes("$seed\$wav",[byte[]]::new(1MB))
    [IO.File]::WriteAllText("$seed.sha256",((Get-FileHash "$seed\$wav").Hash+"  $wav"))
    [IO.File]::WriteAllText("$seed\County\Graphics.json",'{"light":0,"cycle":0}')
    [IO.File]::WriteAllText("$seed\EngineAudio\AudioV2Session.txt",'20261201-000000-000')
    [IO.File]::WriteAllText("$lab\Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll",'fixture')
    [IO.File]::WriteAllText("$lab\Route\Route.txt",'FC-0079')
    $settings=@{Engine="$lab\Mock";Data="$lab\Route";Runs=@('Check4-12');PassThru=$true
        NoDevicePoll=$true;Personal=$true;Farm3ESeed=$true}
    function Get-Process {return $null}
    function Start-Process($FilePath,$ArgumentList,$WorkingDirectory,$WindowStyle,[switch]$PassThru) {
        if ($FilePath -notlike '*\Engine\Binaries\Win64\UnrealEditor.exe' -or $WorkingDirectory -ne $lab -or
            $ArgumentList -notmatch '-UserDir="([^"]+)"') {throw 'Unexpected launch'}
        $dir=$Matches[1]
        $mock.Add($dir)
        $diag="$dir\Saved\ShaderDebugInfo\SM6\Test"
        New-Item -ItemType Directory -Path $diag | Out-Null
        [IO.File]::WriteAllText("$diag\DDCKey-Editor.txt",'identical shader')
        foreach ($file in 'Park.bgra','metrics.csv','retained.png','unique.wav') {
            [IO.File]::WriteAllText("$dir\Saved\$file",'preserve')
        }
        if ($case -eq 'Changed') {[IO.File]::AppendAllText("$dir\Saved\$wav",'new input')}
        if ($case -eq 'Source') {[IO.File]::AppendAllText("$seed\$wav",'replaced')}
        if ($case -eq 'Pinned') {[IO.File]::WriteAllText("$dir\.keep",'pin')}
        $body=@'
Log file open, fixture
LogInit: Command Line: -SaddleCheck -SaddleLayer=4 -SaddleHour=12
County clock preset=0 cycle=0 hour=12.0000
Saddle FC-0079 test layer=4
Saddle scene ready
SaddleCheck courses=6 recoveries=6 failures=0
FireTowerTest PASSED checks=12 failures=0
Log file closed, fixture
'@
        if ($case -eq 'Failed') {$body+=' Fatal error'}
        if ($case -eq 'Preview') {
            $body=$body.Replace('-SaddleCheck','-SaddleViews')+"`nBoathouseCrop BEND active=1`n"
            if ($ArgumentList.Contains('-FlintCountyFarm3E')) {
                $body+="Farm3E active=1 FarmOak active=1 FarmDraw mesh=/Game/ArtLab/Batch01/Meshes/SM_Oak active instances=1`n"
                $body+="FarmBound material=/Game/County/M_Farm3ELane texture=/Game/ArtLab/mock`n"
                $body+="FarmBound material=/Game/County/M_Farm3EField texture=/Game/ArtLab/mock`n"
            }
            $images=New-Item -ItemType Directory -Path "$dir\Saved\Screenshots\WindowsEditor"
            foreach ($i in 0..13) {
                $name="Saddle_C1_${i}_FC22"
                $body+="SaddleView $name Living view $name eye=1 aim=2 hour=12`n"
                [IO.File]::WriteAllText("$images\$name.png",'fixture')
            }
        }
        [IO.File]::WriteAllText("$dir\run.log",$body)
        $task=[pscustomobject]@{ExitCode=0}
        $task | Add-Member ScriptMethod WaitForExit {return $true}
        $task
    }

    foreach ($case in 'Clean','Repeat','Changed','Source','Pinned','Keep','Failed','Budget') {
        $mock=[Collections.Generic.List[string]]::new()
        $options=$settings.Clone()
        $options.Label=$case
        if ($case -eq 'Keep') {$options.KeepArtifacts=$true}
        if ($case -eq 'Budget') {$options.MaxNewMiB=1;$options.Runs=@('Check4-12','Check4-18')}
        if ($case -in 'Failed','Budget') {
            Assert-Refused {& $runner @options 6>$null}
        } else {
            $report=& $runner @options 6>$null
            $record=Get-Content -Raw -LiteralPath $report | ConvertFrom-Json
            Assert-Workflow ($record.Result -eq 'Passed') $case
        }
        Assert-Workflow ($mock.Count -eq 1) "$case launches"
        $p=$mock[0]
        $clean=$case -in 'Clean','Repeat'
        Assert-Workflow ((Test-Path "$p\Saved\$wav") -ne $clean) "$case audio"
        if ($case -eq 'Source') {[IO.File]::WriteAllBytes("$seed\$wav",[byte[]]::new(1MB))}
        Assert-Workflow ((Test-Path "$p\Saved\ShaderDebugInfo\SM6\Test\DDCKey-Editor.txt") -eq ($case -in 'Pinned','Keep','Failed','Budget')) "$case shader"
        if ($clean) {
            Assert-Workflow ($record.Runs[0].Artifacts.Removed -eq 2) 'batch accounting'
            Assert-Workflow (@(Get-Content "$p\scratch.jsonl" | ConvertFrom-Json).Count -eq 2) 'receipt'
            Assert-Workflow ($record.ScratchBytesSaved -ge 1MB) 'net savings'
        }
        foreach ($file in 'Park.bgra','metrics.csv','retained.png','unique.wav') {
            Assert-Workflow ([IO.File]::ReadAllText("$p\Saved\$file") -eq 'preserve') "$case evidence"
        }
    }
    Assert-Workflow ((Get-ChildItem "$lab\Saved\ShaderRepresentatives" -File).Count -eq 1) 'one representative'
    Assert-Workflow ((Get-FileHash "$seed\$wav").Hash -eq (Get-Content "$seed.sha256").Substring(0,64)) 'seed unchanged'
    . "$lab\Tools\TestArtifacts.ps1"
    Assert-Refused {Complete-MotoTestRun $mock[0] Passed}
    Assert-Refused {New-MotoTestRun "$lab\Saved\Sessions\test"}
    Assert-Refused {New-MotoTestRun $mock[0]}
    $case='Preview'
    $mock.Clear()
    foreach ($f in 'Saved\Land11\Yard07\Surface.json','Saved\Land11\Yard07\Route.txt','Saved\Land12\Turn\Landing.bin',
        'Content\County\M_Farm3ELane.uasset','Content\County\M_Farm3EField.uasset','Content\ArtLab\Batch01\Meshes\SM_Oak.uasset') {
        [IO.File]::WriteAllText("$lab\$f",'fixture')
    }
    $page=& "$lab\Tools\Preview.ps1" -Area Farm -Compare 6>$null
    Assert-Workflow ($mock.Count -eq 2 -and (Test-Path -LiteralPath $page)) 'paired preview'
    foreach ($path in $mock) {
        Assert-Workflow (!(Test-Path "$path\Saved\$wav")) 'preview scratch'
        $images=@(Get-ChildItem "$path\Saved\Screenshots\WindowsEditor" -File)
        Assert-Workflow ($images.Count -eq 14) 'preview image count'
        foreach ($f in $images) {
            Assert-Workflow ([IO.File]::ReadAllText($page).Contains(([uri]$f.FullName).AbsoluteUri)) 'original viewer link'
        }
    }
    # Exercise the regression runner with a synthetic verifier and no build.
    @'
param($Engine,[switch]$Inputs)
$log=Join-Path (Split-Path -Parent $PSScriptRoot) 'Saved\Logs\InputTest-60.log'
@('calibration cases=2','buffer checks=2','synthetic disconnect a kill=1',
  'simulated gamepad after flush b kill=2 valid=1','PASSED failures=0') |
    ForEach-Object {"LogTemp: Display: InputTest $_"} | Set-Content -LiteralPath $log
'@ | Set-Content "$lab\Tools\VerifyRide.ps1"
    & "$lab\Tools\VerifyRegression.ps1" -Only Input -Engine "$lab\Mock" 6>$null
    $results=Get-ChildItem "$lab\Saved\Automation\Regression" -Recurse -Filter results.json
    $r=Get-Content -Raw -LiteralPath $results.FullName | ConvertFrom-Json
    Assert-Workflow ($r.status -eq 'Passed' -and ($r.tests | Where-Object id -eq Input).outputBytes -gt 0) 'regression accounting'
    Write-Host 'Offline workflow fixtures passed.'
} finally {
    # Only this fresh GUID fixture, with no junctions.
    if ($id -match '^[0-9a-f]{32}$' -and (Resolve-Path -LiteralPath $lab).Path -ceq "$parent\$id" -and
        !((Get-Item -LiteralPath $lab).Attributes -band [IO.FileAttributes]::ReparsePoint) -and
        !(Get-ChildItem -LiteralPath $lab -Recurse -Force -Attributes ReparsePoint)) {
        Remove-Item -LiteralPath $lab -Recurse -Force
    }
}
