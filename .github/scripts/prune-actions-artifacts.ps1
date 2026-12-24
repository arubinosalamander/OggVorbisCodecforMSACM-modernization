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
Write-Host "Scope: unexpired artifacts for branch $Branch (other branches are untouched)."
Write-Host "Policy: keep newest $KeepPerName eligible artifacts per name; protect artifacts from active or documented runs."
Write-Host ("Mode: " + $(if ($Apply) { "DELETE" } else { "DRY RUN (no changes)" }))

# Protect all run IDs referenced by repository Markdown and the persistent trackers.
$pinnedRunIds = [System.Collections.Generic.HashSet[string]]::new()
$markdownFiles = @(
    Get-ChildItem -Path . -Recurse -File -Filter "*.md" |
        Where-Object {
            $_.FullName -notmatch '[\\/](\.git|build[^\\/]*|external|node_modules|out|dist)[\\/]'
        }
)
foreach ($file in $markdownFiles) {
    $contentText = Get-Content -Raw $file.FullName
    foreach ($match in [regex]::Matches($contentText, "/actions/runs/(\d+)")) {
        [void]$pinnedRunIds.Add($match.Groups[1].Value)
    }
}
foreach ($issueNumber in @(2, 3)) {
    $body = gh api "repos/$Repository/issues/$issueNumber" --jq .body
    if ($LASTEXITCODE -ne 0) { throw "Unable to read issue #$issueNumber; refusing to prune artifacts." }
    foreach ($match in [regex]::Matches(($body -join "`n"), "/actions/runs/(\d+)")) {
        [void]$pinnedRunIds.Add($match.Groups[1].Value)
    }
}

# Preserve artifacts attached to queued or in-progress runs.
$activeRunIds = [System.Collections.Generic.HashSet[string]]::new()
foreach ($status in @("queued", "in_progress")) {
    $runPagesJson = gh api --paginate --slurp "repos/$Repository/actions/runs?branch=$Branch&status=$status&per_page=100"
    if ($LASTEXITCODE -ne 0) { throw "Unable to list $status workflow runs; refusing to prune artifacts." }
    $runPages = $runPagesJson | ConvertFrom-Json
    foreach ($run in @($runPages | ForEach-Object { $_.workflow_runs })) {
        [void]$activeRunIds.Add([string]$run.id)
    }
}
$protectedRunIds = [System.Collections.Generic.HashSet[string]]::new()
foreach ($id in $pinnedRunIds) { [void]$protectedRunIds.Add($id) }
foreach ($id in $activeRunIds) { [void]$protectedRunIds.Add($id) }

# Artifact inventory is small enough for one paginated query; master is never selected.
$pagesJson = gh api --paginate --slurp "repos/$Repository/actions/artifacts?per_page=100"
if ($LASTEXITCODE -ne 0) { throw "Unable to list Actions artifacts." }
$pages = $pagesJson | ConvertFrom-Json
$artifacts = @($pages | ForEach-Object { $_.artifacts })
$branchArtifacts = @($artifacts | Where-Object { $_.workflow_run.head_branch -eq $Branch })
$expiredArtifacts = @($branchArtifacts | Where-Object { $_.expired })
$protectedArtifacts = @($branchArtifacts | Where-Object {
    -not $_.expired -and $protectedRunIds.Contains([string]$_.workflow_run.id)
})
$targetArtifacts = @($branchArtifacts | Where-Object {
    -not $_.expired -and -not $protectedRunIds.Contains([string]$_.workflow_run.id)
})
if ($targetArtifacts.Count -eq 0) {
    Write-Host ("No eligible artifacts. Protected={0}, expired={1}." -f $protectedArtifacts.Count, $expiredArtifacts.Count)
    exit 0
}

$delete = @()
foreach ($group in ($targetArtifacts | Group-Object -Property name)) {
    $ordered = @($group.Group | Sort-Object -Property created_at -Descending)
    if ($ordered.Count -gt $KeepPerName) {
        $delete += $ordered | Select-Object -Skip $KeepPerName
    }
}

$totalBytes = ($branchArtifacts | Where-Object { -not $_.expired } | Measure-Object -Property size_in_bytes -Sum).Sum
$deleteBytes = ($delete | Measure-Object -Property size_in_bytes -Sum).Sum
Write-Host ("Inventory: {0} branch artifacts ({1} across repository); {2} unexpired bytes={3:N2} GiB." -f $branchArtifacts.Count, $artifacts.Count, $targetArtifacts.Count, ($totalBytes / 1GB))
Write-Host ("Protected: {0} artifacts from pinned/active runs; expired: {1}." -f $protectedArtifacts.Count, $expiredArtifacts.Count)
Write-Host ("Selected: {0} artifacts ({1:N2} GiB) for deletion." -f $delete.Count, ($deleteBytes / 1GB))

$delete | Group-Object -Property name | Sort-Object Name | ForEach-Object {
    $bytes = ($_.Group | Measure-Object -Property size_in_bytes -Sum).Sum
    Write-Host ("  {0}: {1} artifacts, {2:N2} MiB" -f $_.Name, $_.Count, ($bytes / 1MB))
}
Write-Host "Complete selected artifact list (review every ID before any deletion):"
$delete | Sort-Object -Property created_at | ForEach-Object {
    Write-Host ("  id={0} name={1} run={2} created={3} size={4:N2} MiB" -f $_.id, $_.name, $_.workflow_run.id, $_.created_at, ($_.size_in_bytes / 1MB))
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
