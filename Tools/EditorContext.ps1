# Read the live editor, never launch it. No session reuse across projects or redirects.
[CmdletBinding()]
param([string]$ExpectedLevel, [switch]$Selection, [ValidateRange(1,65535)][int]$Port=8000)
$ErrorActionPreference='Stop'
if ($Selection -and !$ExpectedLevel) {throw 'Specify the expected level before reading selected actors.'}

function Get-MotoEditorOwner {
    if (!(Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue)) {return}
    $owners=@(Get-NetTCPConnection -State Listen -LocalPort $Port -ErrorAction SilentlyContinue |
        Where-Object LocalAddress -in '127.0.0.1','0.0.0.0','::' | Select-Object -ExpandProperty OwningProcess -Unique)
    if ($owners.Count -ne 1) {return}
    $editor=Get-CimInstance Win32_Process -Filter "ProcessId=$($owners[0]) AND Name='UnrealEditor.exe'"
    $project=Join-Path (Split-Path -Parent $PSScriptRoot) 'MotorcycleSimulator.uproject'
    $cmd=([string]$editor.CommandLine).Replace('/','\')
    if ($cmd -match '(?i)(?:^|\s)-(?:game|run=|server|unattended|playinEditor)' -or
        $cmd -notmatch ('(?:^|\s)"?'+[regex]::Escape($project)+'"?(?:\s|$)')) {return}
    $editor.ProcessId
}

function Send-MotoRequest($Method,$Parameters,$Id) {
    $payload=@{jsonrpc='2.0';method=$Method;params=$Parameters}
    if ($null -ne $Id) {$payload.id=$Id}
    $body=$payload | ConvertTo-Json -Depth 10 -Compress
    $content=[Net.Http.StringContent]::new($body,[Text.Encoding]::UTF8,'application/json')
    $response=$null
    try {
        $response=$client.PostAsync($url,$content).GetAwaiter().GetResult()
        [void]$response.EnsureSuccessStatusCode()
        if ($response.Headers.Contains('Mcp-Session-Id') -and $Method -eq 'initialize') {
            $client.DefaultRequestHeaders.Add('Mcp-Session-Id',$response.Headers.GetValues('Mcp-Session-Id'))
        }
        if ($null -eq $Id) {return}
        $text=$response.Content.ReadAsStringAsync().GetAwaiter().GetResult()
        if ($response.Content.Headers.ContentType.MediaType -eq 'text/event-stream') {
            $text=($text -split "\r?\n" | Where-Object {$_ -match '^data:'} | Select-Object -Last 1) -replace '^data:\s*',''
        }
        $reply=$text | ConvertFrom-Json
        if ($reply.id -ne $Id -or $reply.error -or !$reply.result -or $reply.result.isError) {
            throw "MCP did not accept $Method. Stop and inspect the editor or approval prompt."
        }
        $reply.result
    } finally {
        if ($response) {$response.Dispose()}
        $content.Dispose()
    }
}

function Read-MotoLevel {
    $hello=Send-MotoRequest initialize @{protocolVersion='2025-11-25';capabilities=@{}
        clientInfo=@{name='MotoSim-EditorContext';version='1'}} 1
    if ($hello.serverInfo.name -cne 'unreal-mcp' -or $hello.protocolVersion -notin '2025-11-25','2025-06-18') {
        throw 'Unrecognized MCP server or protocol'
    }
    $client.DefaultRequestHeaders.Add('MCP-Protocol-Version',[string]$hello.protocolVersion)
    Send-MotoRequest 'notifications/initialized' @{} $null
    $tools=(Send-MotoRequest 'tools/list' @{} 2).tools.name
    $operation='EditorToolset.LevelToolset.GetCurrentLevel'
    if ($operation -in $tools) {
        $query=@{name=$operation;arguments=@{}}
    } elseif ('call_tool' -in $tools -and 'list_toolsets' -in $tools) {
        $catalog=Send-MotoRequest 'tools/call' @{name='list_toolsets';arguments=@{}} 3
        if (($catalog.content.text -join ' ') -notmatch '\bEditorToolset\.LevelToolset\b') {
            throw 'No editor level toolset in this session.'
        }
        $query=@{name='call_tool';arguments=@{toolset_name='EditorToolset.LevelToolset'
            tool_name='GetCurrentLevel';arguments=@{}}}
    } else {throw 'Editor level inspection unavailable.'}
    $result=Send-MotoRequest 'tools/call' $query 4
    $values=@($result.content.text) + @($result.structuredContent | ConvertTo-Json -Compress)
    $levels=@([regex]::Matches(($values -join ' '),'/(?:Game|Engine|Temp)/[\w/.-]+') |
        ForEach-Object Value | Sort-Object -Unique)
    if ($levels.Count -ne 1) {throw 'MCP did not identify a unique editor level.'}
    $level=$levels[0]
    if ($ExpectedLevel -and $level -cne $ExpectedLevel) {throw "Expected $ExpectedLevel, found $level. Leave the editor untouched."}
    $context=[ordered]@{Status='Inspected';EditorPid=$owner;Level=$level;Tool='GetCurrentLevel'}
    if ($Selection) {
        if ('EditorToolset.EditorAppToolset.GetSelectedActors' -in $tools) {
            $selectionQuery=@{name='EditorToolset.EditorAppToolset.GetSelectedActors';arguments=@{}}
        } elseif ($query.name -eq 'call_tool' -and ($catalog.content.text -join ' ') -match '\bEditorToolset\.EditorAppToolset\b') {
            $selectionQuery=@{name='call_tool';arguments=@{toolset_name='EditorToolset.EditorAppToolset'
                tool_name='GetSelectedActors';arguments=@{}}}
        } else {throw 'Editor selection inspection unavailable.'}
        $actors=Send-MotoRequest 'tools/call' $selectionQuery 5
        $context.Selection=if ($actors.structuredContent) {$actors.structuredContent} else {$actors.content.text}
    }
    [pscustomobject]$context
}

$owner=Get-MotoEditorOwner
if (!$owner) {
    return [pscustomobject]@{Status='Unavailable';Reason='No verified local editor for this checkout. No request sent.'}
}
Add-Type -AssemblyName System.Net.Http
$url="http://127.0.0.1:$Port/mcp"
$handler=[Net.Http.HttpClientHandler]::new()
$handler.AllowAutoRedirect=$false
$handler.UseProxy=$false
$client=[Net.Http.HttpClient]::new($handler)
try {
    $client.Timeout=[TimeSpan]::FromSeconds(6)
    $client.MaxResponseContentBufferSize=2097152
    $client.DefaultRequestHeaders.Accept.ParseAdd('application/json, text/event-stream')
    Read-MotoLevel
} finally {
    if ($client.DefaultRequestHeaders.Contains('Mcp-Session-Id')) {
        try {$client.DeleteAsync($url).GetAwaiter().GetResult().Dispose()} catch {Write-Warning 'MCP session close failed.'}
    }
    $client.Dispose()
}
