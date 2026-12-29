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
                    if ($Parameters.arguments.tool_name -ceq 'IsPIERunning') {return @{content=@{text='{"returnValue":false}'}}}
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
        $Mesh='/Game/Tree'
        $Selection=$false
        $calls=[Collections.Generic.List[string]]::new()
        function Read-MotoProperty($Set,$Operation,$Values) {
            $calls.Add($Operation)
            if ($Operation -eq 'IsPIERunning') {return $active}
            throw 'MCP refused'
        }
        $active=$true
        Assert-Refused {Read-MotoLevel}
        Assert-Workflow (($calls -join ',') -eq 'IsPIERunning') 'active play blocks reads'
        $calls.Clear()
        $active=$false
        Assert-Refused {Read-MotoLevel}
        Assert-Workflow (($calls -join ',') -eq 'IsPIERunning,GetMaterialSlots') 'stop at refusal without retry'
        Remove-Variable Mesh
        $Material='/Game/Test/Field'
        function Read-MotoProperty($Set,$Operation,$Values) {
            if ($Operation -eq 'IsPIERunning') {return $false}
            Assert-Workflow ($Set -eq 'Material' -and $Operation -eq 'GetStatistics' -and
                $Values.material.refPath -ceq '/Game/Test/Field.Field') 'material read'
            [pscustomobject]@{num_samplers=12}
        }
        Assert-Workflow ((Read-MotoLevel).Statistics.num_samplers -eq 12) 'field statistics'
        $answer='No current level'
        Assert-Refused {Read-MotoLevel}
    } finally {$client.Dispose()}
}

# Do not depend on local content, an engine installation or the real process list.
& {
    $start="$tools\OpenInspectionEditor.ps1"
    $project=(Resolve-Path "$tools\..\MotorcycleSimulator.uproject").Path
    $command='UnrealEditor.exe "'+$project+'"'
    $state=@{Processes=@();Listeners=@();Starts=0}
    function Get-CimInstance {$state.Processes}
    function Get-NetTCPConnection {$state.Listeners}
    function Get-Item($LiteralPath) {[pscustomobject]@{FullName=$LiteralPath;PSDrive=@{Free=100GB}}}
    function Test-Path {return $true}
    function Start-Sleep {}
    function Select-String {return $true}
    function Start-Process($ArgumentList) {
        $state.Starts++
        Assert-Workflow ($ArgumentList -contains '/Game/Maps/FlintBend' -and
            $ArgumentList -contains ('"'+$project+'"') -and $ArgumentList -contains '-ModelContextProtocolStartServer' -and
            $ArgumentList -notcontains '-unattended') 'start chosen editor and map with prompts'
        $state.Processes=@([pscustomobject]@{Name='UnrealEditor.exe';CommandLine=$command;ProcessId=123})
        $state.Listeners=@([pscustomobject]@{LocalPort=8000;LocalAddress='127.0.0.1';OwningProcess=123})
        [pscustomobject]@{Id=123;HasExited=$false}
    }
    function Open-Fixture {& $start -ExpectedLevel /Game/Maps/FlintBend}
    Assert-Workflow (Open-Fixture).StartedHere 'auto-start on idle machine'
    Assert-Workflow (!(Open-Fixture).StartedHere) 'reuse editor'
    $state.Processes[0].CommandLine=$command+' -game'
    Assert-Refused {Open-Fixture}
    $state.Processes[0].CommandLine='UnrealEditor.exe Other.uproject'
    Assert-Refused {Open-Fixture}
    $state.Processes[0].CommandLine=$command
    $state.Listeners[0].OwningProcess=789
    Assert-Refused {Open-Fixture}
    $state.Processes=@()
    Assert-Refused {Open-Fixture}
    $state.Listeners=@()
    $state.Processes=@([pscustomobject]@{Name='UnrealBuildTool.exe'})
    Assert-Refused {Open-Fixture}
    Assert-Workflow ($state.Starts -eq 1) 'no competing launch'
}

$parent=Join-Path (Split-Path -Parent $tools) 'Saved\WorkflowTests'
$id=[guid]::NewGuid().ToString('N')
$lab=Join-Path $parent $id
New-Item -ItemType Directory -Path $lab | Out-Null
try {
    # No network or Unreal. Exercise the same receipt validation used at handoff.
    & {
        $check="$tools\TestEditorHandoff.ps1"
        $record="$lab\record.json"
        $file="$lab\proof.json"
        $proj=(Resolve-Path "$tools\..\MotorcycleSimulator.uproject").Path
        $row=@{Milestone='Oak';Revision='fixture';Context='build1';Status='Verified via repository MCP probe'
            Project=$proj;Session='123';Level='/Game/Maps/FlintBend';Client='probe';Target='/Game/Test.Oak'
            Operation='GetLodCount';Result='3';Evidence='proof.json';Decision='keep';Runtime='check placement'}
        $proof=$row.Clone()
        $proof.Playing=$false
        $proof.Output=@{Status='Inspected';Level=$row.Level;Project=$proj;EditorPid=123;Mesh=$row.Target;Playing=$false;Lods=3}
        function Write-Proof {
            $proof | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $file -Encoding UTF8
            $row.SHA256=(Get-FileHash $file).Hash
        }
        function Confirm-Example {
            ConvertTo-Json -InputObject @($row) -Depth 5 | Set-Content $record -Encoding UTF8
            & $check -Record $record -Revision fixture -Context build1 -Milestone Oak -LiveTarget @{Oak='/Game/Test.Oak'}
        }
        Write-Proof
        Assert-Workflow (Confirm-Example).Complete 'probe object'
        $row.Operation=$proof.Operation='GetStatistics'
        $row.Result='{"num_samplers":12}'
        $proof.Output.Statistics=@{num_samplers=12}
        Write-Proof
        Assert-Refused {Confirm-Example} # Matching mesh path cannot establish a material read.
        $proof.Output.Material=$row.Target
        Write-Proof
        Assert-Workflow (Confirm-Example).Complete 'material receipt'
        $row.Operation=$proof.Operation='GetLodCount'
        $row.Result='3'
        $row.Status=''
        Assert-Refused {Confirm-Example}
        $row.Status='Verified via registered MCP'
        $row.Client=$proof.Client='registered'
        $proof.Output=@{returnValue=3}
        Write-Proof
        Assert-Workflow (Confirm-Example).Complete 'registered object'
        $row.Revision='stale'
        Assert-Refused {Confirm-Example}
        $row.Revision='fixture'
        $row.Evidence='missing.json'
        Assert-Refused {Confirm-Example}
        $row.Evidence='proof.json'
        foreach ($bad in @(@{Playing=$true},@{Denied=$true},@{Level='/Game/Other'},@{Project='Wrong'},
            @{Output=@{serverInfo='handshake'}},@{Operation='GetCurrentLevel'},@{Target='/Game/Other'})) {
            $original=$proof.Clone()
            foreach ($k in $bad.Keys) {$proof[$k]=$bad[$k]}
            Write-Proof
            Assert-Refused {Confirm-Example}
            $proof=$original
        }
        $row.Status='Blocked or unavailable'
        Assert-Refused {Confirm-Example}
        $row.Reason='Editor unavailable'
        $row.Alternate='Read runtime log'
        Assert-Workflow (!(Confirm-Example).Complete) 'unavailable stays open'
        $row.Status='Runtime or offline only'
        $row.Client='none'
        $row.Reason='Road graph has no editor representation'
        $row.Target='network.json'
        $row.Operation='test_network'
        $row.Result='passed'
        $row.Alternate='offline GIS assertions'
        Assert-Refused {Confirm-Example}
        $row.Target='/Game/Test.Oak'
        Assert-Refused {Confirm-Example}
        $row.Target='network.json'
        $row.Milestone='Graph'
        ConvertTo-Json -InputObject @($row) -Depth 5 | Set-Content $record -Encoding UTF8
        Assert-Refused {& $check -Record $record -Revision fixture -Context build1 -Milestone Graph}
        Assert-Refused {& $check -Record $record -Revision fixture -Context build1 -Milestone Graph -OfflineMilestone Graph -LiveTarget @{Graph='/Game/Test.Oak'}}
        Assert-Workflow (& $check -Record $record -Revision fixture -Context build1 -Milestone Graph -OfflineMilestone Graph).Complete 'offline GIS'
    }
    foreach ($d in 'Tools\SaddleGap','Tools\MapC','Saved\ArtLab01\Seed\County','Saved\ArtLab01\Seed\EngineAudio',
        'Saved\Land11\Yard07','Saved\Land12\Turn','Content\County','Content\ArtLab\Batch01\Meshes',
        'Saved\Logs','Source','Binaries\Win64','Route') {
        New-Item -ItemType Directory -Path "$lab\$d" | Out-Null
    }
    foreach ($file in 'TestArtifacts.ps1','StorageBudget.ps1','RegressionInventory.ps1','DevelopmentStorage.ps1','RecordingLifecycle.py','Preview.ps1','VerifyRegression.ps1','MapC\FarmPreview.ps1','MapC\FarmPreview.html') {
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
        if ($case -eq 'Missing') {[IO.File]::Move("$seed\$wav","$seed\moved.wav")}
        if ($case -eq 'Interrupted') {throw 'Synthetic process launch failure'}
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

    foreach ($case in 'Clean','Repeat','Changed','Source','Pinned','Keep','Failed','Budget','Missing','Interrupted','Lower_Case') {
        $mock=[Collections.Generic.List[string]]::new()
        $options=$settings.Clone()
        $options.Label=$case
        if ($case -eq 'Keep') {$options.KeepArtifacts=$true}
        if ($case -eq 'Budget') {$options.MaxNewMiB=1;$options.Runs=@('Check4-12','Check4-18')}
        if ($case -eq 'Lower_Case') {$options.Runs=@('check4-12')}
        if ($case -in 'Failed','Budget','Interrupted') {
            Assert-Refused {& $runner @options 6>$null}
        } else {
            $report=& $runner @options 6>$null
            $record=Get-Content -Raw -LiteralPath $report | ConvertFrom-Json
            Assert-Workflow ($record.Result -eq 'Passed') $case
        }
        if ($case -eq 'Budget') {
            Assert-Workflow ($mock.Count -eq 0) 'batch limit before first launch'
            continue
        }
        Assert-Workflow ($mock.Count -eq 1) "$case launches"
        $p=$mock[0]
        if ($case -eq 'Interrupted') {
            $receipt=Get-Content -Raw (Get-ChildItem "$lab\Saved\SaddleGap01\Checks\*Interrupted.json").FullName | ConvertFrom-Json
            Assert-Workflow ($receipt.RetainedBytes -gt 1MB -and $receipt.Result -eq 'Failed') 'incomplete launch charged'
            continue
        }
        $clean=$case -in 'Clean','Repeat','Lower_Case'
        Assert-Workflow ((Test-Path "$p\Saved\$wav") -ne $clean) "$case audio"
        if ($case -in 'Source','Missing') {[IO.File]::WriteAllBytes("$seed\$wav",[byte[]]::new(1MB))}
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
    $cli="$lab\Tools\DevelopmentStorage.ps1"
    $state=& $cli Status
    Assert-Workflow ($state.Limit -eq 5GB -and $state.ChargedBytes -gt 10MB) 'default persistent budget'
    $ledger="$lab\Saved\DevelopmentStorage\current.json"
    $entries=(Get-Content $ledger -Raw | ConvertFrom-Json).Entries
    Assert-Workflow (@($entries | Where-Object Purpose -like 'Preview Farm Daylight *').Count -eq 2) 'both variants charged'
    Assert-Workflow (@($entries | Where-Object Status -eq 'Failed').Count -ge 2) 'failed and incomplete tests charged'
    Assert-Refused {& $cli Begin -Assignment Reset}
    Assert-Refused {& $cli Extend -Assignment $state.Assignment -LimitGiB 10}
    Assert-Refused {Start-MotoOutput $mock[0] 1GB 'no justification'}
    Assert-Refused {Start-MotoOutput $mock[0] 6GB 'oversize' 'large fixture'}
    Assert-Workflow ((Get-MotoProjection Check '-P021Capture' 0 0) -ge 829440000) 'BGRA forecast'
    & {
        function Get-MotoFreeBytes {30GB+20MB}
        Assert-Refused {Start-MotoOutput $mock[0] 96MB 'low disk'}
        $fake=[pscustomobject]@{HasExited=$false}
        $fake | Add-Member ScriptMethod Kill {$this.HasExited=$true}
        $fake | Add-Member ScriptMethod WaitForExit {return $true}
        Assert-Refused {Watch-MotoOutput @{Estimate=96MB} $fake}
        Assert-Workflow $fake.HasExited 'active low space guard'
    }
    $ticket=Start-MotoOutput $mock[0] 4GB 'reserved future work' 'synthetic'
    Assert-Refused {Start-MotoOutput $mock[0] 1GB 'cumulative' 'synthetic'}
    Complete-MotoOutput $ticket 'Timeout' 10MB 10MB -Incomplete
    $recovered=& $cli Status
    Assert-Workflow ($recovered.OpenOrIncomplete -eq 0 -and $recovered.ChargedBytes -ge 4GB) 'crash recovery retains reservation'
    Assert-Workflow ((& $cli Status).ChargedBytes -eq $recovered.ChargedBytes) 'repeat inventory'
    $end=& $cli End
    Assert-Workflow (!$end.Closed -and $end.State -eq 'PendingReview' -and $end.LastReview.unreviewed -ge 28) 'Saddle Gap captures block closure'
    Assert-Workflow (!(Test-Path "$lab\Saved\DevelopmentStorage\closed-$($state.Assignment).json")) 'no false archive'
    $py=if ($env:UE59_ROOT) {"$env:UE59_ROOT\Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe"} else {
        "$HOME\Epic Games\UE_5.9\Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe"}
    if (!(Test-Path $py)) {$py='python'}
    function Set-FixtureHold($review,$classification) {
        $paths=Get-Content -Raw -LiteralPath "$lab\$($review.pendingReport)" | ConvertFrom-Json
        [IO.File]::WriteAllLines("$lab\sequence.txt",[string[]]$paths.path)
        & $py -B "$lab\Tools\RecordingLifecycle.py" review --files-from sequence.txt --assignment $state.Assignment --purpose 'Exercise retention' --test 'Fixture runs' --status $classification --reason 'Test evidence' --until 'Fixture exits' | Out-Null
        Assert-Workflow ($LASTEXITCODE -eq 0) 'review accepted'
    }
    Set-FixtureHold $end.LastReview uncertain
    $end=& $cli End
    Assert-Workflow (!$end.Closed -and $end.LastReview.uncertain -gt 0) 'uncertain is protected and pending'
    Set-FixtureHold $end.LastReview comparison
    Assert-Workflow ((& $cli End).Closed -and (& $cli End).Closed) 'reviewed closure and repeat'
    $checks="$lab\Saved\Private\Ride\Support\Checks"
    New-Item -ItemType Directory -Path "$checks\Previous" | Out-Null
    [IO.File]::WriteAllBytes("$checks\Previous\hold.png",[byte[]]::new(100))
    $overnight=& $cli Begin -Assignment OvernightTest -Mode Overnight
    Assert-Workflow ($overnight.Limit -eq 15GB -and !$overnight.Closed) 'overnight'
    $extended=& $cli Extend -Assignment OvernightTest -LimitGiB 16 -Authorization 'synthetic test'
    Assert-Workflow ($extended.Limit -eq 16GB) 'explicit extension'
    Assert-Workflow ((& $cli Begin -Assignment OvernightTest -Mode Overnight).Limit -eq 16GB) 'idempotent begin'
    & {
        function Start-Process($FilePath,$ArgumentList,$WorkingDirectory,$WindowStyle,[switch]$PassThru) {
            $dest=if ($ArgumentList -like '-Verify*') {(New-Item -ItemType Directory "$checks\New$ArgumentList").FullName} else {$ArgumentList}
            [IO.File]::WriteAllBytes("$dest\capture.png",[byte[]]::new(23))
            $task=[pscustomobject]@{ExitCode=0;HasExited=$true}
            $task | Add-Member ScriptMethod WaitForExit {return $true}
            $task
        }
        & $cli Run -FilePath fixture -Arguments '-Verify' -ChecksRoot $checks -EstimateMiB 1 -Purpose Private 6>$null
        Assert-Workflow ((& $cli Status).ChargedBytes -eq 23) 'private profile excludes older evidence'
        & $cli Run -FilePath fixture -Arguments '-Verify2' -ChecksRoot $checks -EstimateMiB 1 -Purpose Private2 6>$null
        & $cli Run -FilePath fixture -Arguments '{Output}' -EstimateMiB 1 -Purpose Custom 6>$null
        $end=& $cli End
        Assert-Workflow (!$end.Closed -and $end.LastReview.unreviewed -eq 3 -and $end.LastReview.recordingBytes -eq 69 -and $end.ChargedBytes -gt 69) 'two private runs and custom evidence each counted once'
        $state=$overnight
        Set-FixtureHold $end.LastReview comparison
        $session=(& $py -B "$lab\Tools\RecordingLifecycle.py" new --assignment OvernightTest --purpose Smoke | ConvertFrom-Json)
        $clip="$($session.directory)/synthetic-unique-$id.mp4"
        [IO.File]::WriteAllText("$lab\$clip",'retired')
        [IO.File]::WriteAllText("$lab\Saved\findings.md",'Fixture result')
        & $py -B "$lab\Tools\RecordingLifecycle.py" review $clip --assignment OvernightTest --purpose Smoke --status analyzed --reason 'Analysis complete' --until 'Captured finding' --verified --evidence Saved/findings.md | Out-Null
        Assert-Workflow ($LASTEXITCODE -eq 0) 'synthetic removal certified'
        $viewer="$lab\Saved\Previews\broken.html"
        [IO.File]::WriteAllText($viewer,'<img src="missing.png">')
        $blocked=& $cli End
        Assert-Workflow (!$blocked.Closed -and $blocked.LastReview.viewerIssues -eq 1 -and (Test-Path "$lab\$clip")) 'viewer blocks cleanup and closure'
        [IO.File]::WriteAllText($viewer,'<p>Retired preview</p>')
        & $py -B "$lab\Tools\RecordingLifecycle.py" review $clip --assignment OvernightTest --purpose Smoke --status analyzed --release uncertain --reason 'Resolved' --until 'Captured finding' --verified --evidence Saved/findings.md | Out-Null
        $closed=& $cli End
        Assert-Workflow ($closed.Closed -and $closed.LastReview.removed -eq 1 -and !(Test-Path "$lab\$clip")) 'verified removal allows clean closure'
    }
    # The shader module is separately linked. Its public interface is still shared.
    $private="$lab\Source\CountyShade\Private"
    New-Item -ItemType Directory $private | Out-Null
    $cpp="$private\CountyShade.cpp"
    $product="$lab\Binaries\Win64\UnrealEditor-CountyShade.dll"
    $cpp,$product | ForEach-Object {[IO.File]::WriteAllText($_,'fixture')}
    [IO.File]::SetLastWriteTimeUtc($product,[datetime]::UtcNow.AddMinutes(1))
    & "$lab\Tools\VerifyRegression.ps1" -Only Input -Engine "$lab\Mock" 6>$null
    [IO.File]::SetLastWriteTimeUtc($cpp,[datetime]::UtcNow.AddMinutes(2))
    Assert-Refused {& "$lab\Tools\VerifyRegression.ps1" -Only Input -Engine "$lab\Mock" 6>$null}
    [IO.File]::SetLastWriteTimeUtc($cpp,[datetime]::UtcNow)
    [IO.File]::WriteAllText("$private\Shared.h",'fixture')
    Assert-Refused {& "$lab\Tools\VerifyRegression.ps1" -Only Input -Engine "$lab\Mock" 6>$null}
    Write-Host 'Offline workflow fixtures passed.'
} finally {
    # Only this fresh GUID fixture, with no junctions.
    if ($id -match '^[0-9a-f]{32}$' -and (Resolve-Path -LiteralPath $lab).Path -ceq "$parent\$id" -and
        !((Get-Item -LiteralPath $lab).Attributes -band [IO.FileAttributes]::ReparsePoint) -and
        !(Get-ChildItem -LiteralPath $lab -Recurse -Force -Attributes ReparsePoint)) {
        Remove-Item -LiteralPath $lab -Recurse -Force
    }
}
