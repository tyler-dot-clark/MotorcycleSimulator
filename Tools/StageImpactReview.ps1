# For disposable capture profiles only.
function Get-ImpactReviewOptions([string]$SavedDir,[string]$BankDir,[string]$Mode) {
    $opts=' -ImpactAudit'
    if ($Mode -eq 'Reference') { return $opts }
    $opts+=' -ImpactAudition'
    if ($Mode -eq 'Body') { $opts+=' -NoRubberChirp' }
    if ($Mode -eq 'Tire') { $opts+=' -NoRecordedBody' }
    if ($Mode -ne 'Missing') {
        $dest=New-Item -ItemType Directory -Path "$SavedDir\ImpactAudio"
        foreach ($name in 'Chassis','ForkLoad','SteelLoad','Trunk','Soil','RubberChirp') {
            if ($Mode -eq 'MissingSteel' -and $name -eq 'SteelLoad') { continue }
            [IO.File]::Copy((Resolve-Path -LiteralPath "$BankDir\$name.wav").Path,"$dest\$name.wav",$false)
        }
    }
    return $opts
}
