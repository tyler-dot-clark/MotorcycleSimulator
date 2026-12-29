# Explicit local pilot only. No force copies, asset renames or source edits.
param([Parameter(Mandatory)][string]$LabContent)
$ErrorActionPreference='Stop'
if(Get-Process 'UnrealEditor*','MotorcycleSimulator*' -ErrorAction SilentlyContinue){ throw 'Editor or rider active' }
if(!(Test-Path MotorcycleSimulator.uproject) -or !(Test-Path (Join-Path $LabContent '../MotoSim_ArtLab.uproject'))){throw 'Project mismatch'}
$audit=Get-Content "$(Get-Content Saved/Ranch01/Audit.txt)/result.json" -Raw|ConvertFrom-Json
foreach($name in 'FC_HO_002_r01','FC_HO_005_r01','FC_HO_007_r03'){
 $source=Join-Path $LabContent "Ranch01/$name"
 $dest="Content/Ranch01/$name"
 $mesh='SM_'+$name.Substring(0,9)
 $record=$audit.($name.Replace('_','-'))
 if($record.error -or $record.path -cne "/Game/Ranch01/$name/$mesh.$mesh" -or $record.bindings.Count -ne 12){throw "Unverified $name"}
 $names=@($mesh)+@($record.slots|ForEach-Object{"M_$_"})+@($record.textures.psobject.Properties.Name)
 if($names.Count -ne 18 -or (Get-ChildItem $source -File).Count -ne 18){throw "Unexpected payload $name"}
 git check-ignore -q "$dest/$mesh.uasset"
 if($LASTEXITCODE){throw 'Missing private content exclusion'}
 if(!(Test-Path $dest)){New-Item -ItemType Directory $dest|Out-Null}
 foreach($stem in $names){
   if($stem -notmatch '^[A-Za-z0-9_]+$'){throw 'Invalid asset name'}
   $a="$source/$stem.uasset"
   $b="$dest/$stem.uasset"
   if(!(Test-Path $b)){[System.IO.File]::Copy((Resolve-Path $a).Path,(Join-Path (Resolve-Path $dest).Path "$stem.uasset"),$false)}
   if((Get-FileHash $a).Hash -ne (Get-FileHash $b).Hash){throw "Mismatch $b"}
 }
 Write-Output "$name verified $($names.Count)"
}
