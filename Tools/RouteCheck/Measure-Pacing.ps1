# Supply one log per independent playtest. Each completion already includes earlier attempts.
[CmdletBinding()]
param(
    [string[]] $Log = @((Join-Path $PSScriptRoot '../../LostScore/LostScore/Saved/Logs/LostScore.log')),
    [switch] $IncludeChecks
)

$ErrorActionPreference = 'Stop'
$pattern = 'CastleNode chapter=(\d+) room=(\d+) active=([\d.]+) min=(\d+) max=(\d+) clear=1 route=(\w+) name=(.+)$'
$samples = @{}
foreach ($path in ($Log | Select-Object -Unique)) {
    $seen = @{}
    $lines = Get-Content -LiteralPath $path -Encoding UTF8
    if (!$IncludeChecks -and ($lines -match 'ChapterCheck \d+ step \d+')) {
        Write-Warning "Skipping automated run $path"
        continue
    }
    foreach ($line in $lines) {
        if ($line -notmatch $pattern) { continue }
        $id = [int]$Matches[2]
        if ($seen.ContainsKey($id)) { continue }
        $seen[$id] = $true
        if (!$samples.ContainsKey($id)) {
            $samples[$id] = @{
                Chapter=[int]$Matches[1]; Name=$Matches[7].Trim(); Route=$Matches[6]
                Min=[int]$Matches[4]; Max=[int]$Matches[5]; Times=@()
            }
        }
        $samples[$id].Times += [double]::Parse($Matches[3], [cultureinfo]::InvariantCulture)
    }
}
if (!$samples.Count) {
    Write-Warning 'No completed CastleNode entries in the selected logs.'
    return
}
$report = foreach ($id in $samples.Keys) {
    $row = $samples[$id]
    $sorted = @($row.Times | Sort-Object)
    $n = $sorted.Count
    $seconds = ($sorted[[math]::Floor(($n-1)/2)] + $sorted[[math]::Floor($n/2)]) / 2
    $result = if ($seconds -lt $row.Min) { 'Short' } elseif ($seconds -gt $row.Max) { 'Long' } else { 'InRange' }
    [pscustomobject]@{
        Chapter=$row.Chapter
        Room=$id
        Route=$row.Route
        Name=$row.Name
        Samples=$n
        MedianSec=[math]::Round($seconds,2)
        TargetSec="$($row.Min)-$($row.Max)"
        Result=$result
    }
}
$report | Sort-Object Chapter,Room
