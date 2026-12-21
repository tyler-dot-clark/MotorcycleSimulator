# Follow the approved standalone when refreshing a package or staging a comparison.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$path=Join-Path $root 'Flint County.lnk'
$local=Join-Path $root 'LocalBuilds\FlintCounty'
$impact=''
if (Test-Path -LiteralPath $path) {
    $link=(New-Object -ComObject WScript.Shell).CreateShortcut($path)
    if ($link.Description -ne 'MotorcycleSimulator personal ride - Flint County' -or
        $link.Arguments -notmatch ' -UserDir="([^"]+)"') { throw "Unexpected personal shortcut: $path" }
    $profile=(Resolve-Path -LiteralPath $Matches[1]).Path
    if ($profile -ne $local) {
        $parent=Split-Path -Parent $profile
        if ((Split-Path -Parent $parent) -ne (Join-Path $root 'LocalBuilds') -or
            (Split-Path -Leaf $parent) -notin 'Overnight','AfterDark','ImpactAudition' -or
            !(Test-Path -LiteralPath "$profile\Saved\EngineAudio\AudioV2Session.txt")) {
            throw "Unexpected or incomplete personal profile: $profile"
        }
        $local=$profile
    }
    if ($link.Arguments -match ' -ImpactAudition\b') { $impact=' -ImpactAudition' }
}
[pscustomobject]@{Directory=$local; Impact=$impact}
