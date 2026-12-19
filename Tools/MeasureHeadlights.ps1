# Read matching helmet captures. Use -Cases Dark,Left,Right for steering or
# -Cases Right -Left .6 -Right .98 -Center .8 to sample the right side alone.
# Coordinates are fractions of the frame. Positive X points right, Y down.
param(
    [Parameter(Mandatory)][string]$Directory,
    [string[]]$Cases='Day,Shade,Golden,Dark,Left,Right',
    [string]$Suffix='',
    [double]$Left=.06, [double]$Right=.94, [double]$Center=.50, [double]$Radius=.022,
    [double]$Top=.314, [double]$FarEnd=.36, [double]$NearStart=.47, [double]$Bottom=.54,
    [ValidateRange(1,16)][int]$Step=4,
    [ValidateRange(0,255)][double]$Floor=4
)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
if (!(0 -le $Left -and $Left -le $Center-$Radius -and $Radius -gt 0 -and $Center+$Radius -le $Right -and $Right -le 1 -and
      0 -le $Top -and $Top -lt $FarEnd -and $FarEnd -lt $NearStart -and $NearStart -lt $Bottom -and $Bottom -le 1)) {
    throw 'Check normalized crop, center strip and far/mid/near boundaries.'
}

function Measure-RoadDelta($Name,$Mode,$Before,$After) {
    $w=$Before.Width
    $h=$Before.Height
    if ($After.Width -ne $w -or $After.Height -ne $h) { throw "$Name $Mode frame size mismatch" }
    $sum=0.; $sx=0.; $sy=0.; $sxx=0.
    $count=0,0,0
    $delta=0.,0.,0.
    for ($y=[Math]::Ceiling($h*$Top); $y -lt $h*$Bottom; $y+=$Step) {
        $band=if ($y -lt $h*$FarEnd) { 0 } elseif ($y -lt $h*$NearStart) { 1 } else { 2 }
        for ($x=[Math]::Ceiling($w*$Left); $x -lt $w*$Right; $x+=$Step) {
            $a=$Before.GetPixel($x,$y)
            $b=$After.GetPixel($x,$y)
            # Signed display luma difference in 8-bit code values, not lux.
            $d=.2126*($b.R-$a.R)+.7152*($b.G-$a.G)+.0722*($b.B-$a.B)
            if ([Math]::Abs($x/$w-$Center) -le $Radius) {
                $count[$band]++
                $delta[$band]+=$d
            }
            # Compute centroid and lateral spread in the whole crop. Reject small temporal fluctuations.
            if ($d -le $Floor) { continue }
            $mass=$d-$Floor
            $sum+=$mass; $sx+=$mass*$x; $sy+=$mass*$y; $sxx+=$mass*$x*$x
        }
    }
    if ($count -contains 0) { throw 'Too few samples. Reduce Step or widen the center strip and bands.' }
    $xPct=$yPct=$sigmaPct=$null
    if ($sum) {
        $meanX=$sx/$sum
        $xPct=[Math]::Round(100*$meanX/$w,2)
        $yPct=[Math]::Round(100*$sy/$sum/$h,2)
        $width=[Math]::Sqrt([Math]::Max(0.,$sxx/$sum-$meanX*$meanX))
        $sigmaPct=[Math]::Round(100*$width/$w,2)
    }
    [pscustomobject]@{
        Scene=$Name
        Delta=$Mode
        Far=[Math]::Round($delta[0]/$count[0],2)
        Mid=[Math]::Round($delta[1]/$count[1],2)
        Near=[Math]::Round($delta[2]/$count[2],2)
        Xpct=$xPct
        Ypct=$yPct
        SigmaXpct=$sigmaPct
    }
}

foreach ($scene in ($Cases -split ',')) {
    $frames=@{}
    try {
        foreach ($state in 'Off','Low','High') {
            $prefix="Beam$scene$state$Suffix"
            $filter=if ($Suffix) { "$prefix.png" } else { "$prefix*.png" }
            $file=Get-ChildItem -LiteralPath $Directory -File -Filter $filter |
                Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
            if (!$file) { throw "Missing $filter in $Directory" }
            Write-Verbose $file.FullName
            $frames[$state]=[Drawing.Bitmap]::new($file.FullName)
        }
        Measure-RoadDelta $scene 'Low-Off'  $frames.Off $frames.Low
        Measure-RoadDelta $scene 'High-Off' $frames.Off $frames.High
        Measure-RoadDelta $scene 'High-Low' $frames.Low $frames.High
    } finally {
        foreach ($frame in $frames.Values) { $frame.Dispose() }
    }
}
