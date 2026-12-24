param(
    [string]$Repository = "",
    [string]$Branch = "ffmpeg-integration",
    [int]$KeepPerName = 3,
    [switch]$Apply
)

$ErrorActionPreference = "Stop"
if (-not $Repository) {
    $Repository = (gh repo view --json nameWithOwner --jq .nameWithOwner).Trim()
}
if ($KeepPerName -lt 1) { throw "KeepPerName must be at least 1." }

Write-Host "Repository: $Repository"
Write-Host "Scope: branch $Branch (artifacts on other branches are untouched)."
Write-Host "Policy: keep newest $KeepPerName artifacts per artifact name."
Write-Host ("Mode: " + $(if ($Apply) { "DELETE" } else { "DRY RUN (no changes)" }))

# --slurp combines all paginated API responses into one JSON array.
$pagesJson = gh api --paginate --slurp "repos/$Repository/actions/artifacts?per_page=100"
if ($LASTEXITCODE -ne 0) { throw "Unable to list Actions artifacts." }
$pages = $pagesJson | ConvertFrom-Json
$artifacts = @($pages | ForEach-Object { $_.artifacts })
$targetArtifacts = @($artifacts | Where-Object { $_.workflow_run.head_branch -eq $Branch })
if ($targetArtifacts.Count -eq 0) {
    Write-Host "No artifacts found."
    exit 0
}

$delete = @()
foreach ($group in ($targetArtifacts | Group-Object -Property name)) {
    $ordered = @($group.Group | Sort-Object -Property created_at -Descending)
    if ($ordered.Count -gt $KeepPerName) {
        $delete += $ordered | Select-Object -Skip $KeepPerName
    }
}

$totalBytes = ($targetArtifacts | Measure-Object -Property size_in_bytes -Sum).Sum
$deleteBytes = ($delete | Measure-Object -Property size_in_bytes -Sum).Sum
Write-Host ("Found: {0} artifacts on selected branch ({1} across repository); {2} names, {3:N2} GiB on selected branch." -f $targetArtifacts.Count, $artifacts.Count, (($targetArtifacts | Select-Object -ExpandProperty name -Unique).Count), ($totalBytes / 1GB))
Write-Host ("Selected: {0} artifacts ({1:N2} GiB) for deletion." -f $delete.Count, ($deleteBytes / 1GB))

$delete | Group-Object -Property name | Sort-Object Name | ForEach-Object {
    $bytes = ($_.Group | Measure-Object -Property size_in_bytes -Sum).Sum
    Write-Host ("  {0}: {1} artifacts, {2:N2} MiB" -f $_.Name, $_.Count, ($bytes / 1MB))
}

Write-Host "Oldest selected artifacts (sample):"
$delete | Sort-Object -Property created_at | Select-Object -First 10 | ForEach-Object {
    Write-Host ("  id={0} name={1} created={2} size={3:N2} MiB" -f $_.id, $_.name, $_.created_at, ($_.size_in_bytes / 1MB))
}

if (-not $Apply) {
    Write-Host "Nothing was deleted. Review the selection, then rerun with -Apply."
    exit 0
}

$confirmation = Read-Host "Type DELETE to permanently delete the selected artifacts"
if ($confirmation -cne "DELETE") {
    Write-Host "Confirmation did not match. Nothing was deleted."
    exit 1
}

$done = 0
foreach ($artifact in $delete) {
    gh api --method DELETE "repos/$Repository/actions/artifacts/$($artifact.id)" | Out-Null
    if ($LASTEXITCODE -ne 0) {
        Write-Warning "Deletion failed for artifact $($artifact.id) ($($artifact.name)); continuing."
        continue
    }
    $done++
    if (($done % 25) -eq 0) { Write-Host ("Deleted {0}/{1}" -f $done, $delete.Count) }
}
Write-Host ("Deletion requests completed: {0}/{1}" -f $done, $delete.Count)
