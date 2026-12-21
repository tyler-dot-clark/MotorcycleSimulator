# Development-only convenience links. Run after SetupLocalRide.ps1 -Verify.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$shell=New-Object -ComObject WScript.Shell
$source=$shell.CreateShortcut((Resolve-Path "$root\Flint County.lnk").Path)
if ($source.Description -ne 'MotorcycleSimulator personal ride - Flint County' -or
    !(Test-Path -LiteralPath $source.TargetPath -PathType Leaf) -or
    $source.Arguments -match '-OriginalRiderExperience|-PreviousRiderExperience|-RiderPeriphery|-unattended|-nosound|-muteaudio') {
    throw 'Expected the verified personal standalone shortcut.'
}
$folder=Join-Path $root 'LocalBuilds\Shortcuts'
New-Item -ItemType Directory -Path $folder -Force | Out-Null
foreach ($mode in 'Original','Previous','New') {
    $name="Flint County $([char]0x2014) $mode Rider Experience"
    $file=Join-Path $folder "$name.lnk"
    $link=$shell.CreateShortcut($file)
    $description="MotorcycleSimulator developer comparison - $mode"
    if ((Test-Path -LiteralPath $file) -and $link.Description -ne $description) {
        throw "Existing shortcut not managed by this script: $file"
    }
    $options=$source.Arguments
    if ($mode -eq 'Original') { $options+=' -OriginalRiderExperience' }
    if ($mode -eq 'Previous') { $options+=' -PreviousRiderExperience' }
    $link.TargetPath=$source.TargetPath
    $link.WorkingDirectory=$source.WorkingDirectory
    $link.Arguments=$options
    $link.Description=$description
    $link.WindowStyle=1
    $link.Save()
    $check=$shell.CreateShortcut($file)
    if ($check.Arguments -cne $options -or $check.TargetPath -ne $source.TargetPath -or
        $check.WorkingDirectory -ne $source.WorkingDirectory) { throw "Shortcut mismatch: $name" }
    Write-Output "Ready: $name"
}
