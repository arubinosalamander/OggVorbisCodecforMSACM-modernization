param(
    [string]$Repository = "",
    [string]$Branch = "ffmpeg-integration",
    [int]$KeepPerWorkflow = 20,
    [switch]$Apply
)

$ErrorActionPreference = "Stop"
if (-not $Repository) {
    $Repository = (gh repo view --json nameWithOwner --jq .nameWithOwner).Trim()
}
if ($KeepPerWorkflow -lt 1) { throw "KeepPerWorkflow must be at least 1." }

Write-Host "Repository: $Repository"
Write-Host "Scope: completed runs for branch $Branch."
Write-Host "Policy: keep newest $KeepPerWorkflow completed runs per workflow, all active runs, and every run linked from local Markdown plus issues #2/#3."
Write-Host ("Mode: " + $(if ($Apply) { "DELETE" } else { "DRY RUN (no changes)" }))

$pinned = [System.Collections.Generic.HashSet[string]]::new()
# Scan repository Markdown, including root handoff files such as PROJECT-STATUS.md
# and AGENTS.md. Exclude generated/build trees so stale local outputs cannot pin runs.
$markdownFiles = @(
    Get-ChildItem -Path . -Recurse -File -Filter "*.md" |
        Where-Object {
            $_.FullName -notmatch '[\\/](\.git|build[^\\/]*|external|node_modules|out|dist)[\\/]'
        }
)
foreach ($file in $markdownFiles) {
    $content = Get-Content -Raw $file.FullName
    foreach ($match in [regex]::Matches($content, "/actions/runs/(\d+)")) {
        [void]$pinned.Add($match.Groups[1].Value)
    }
}
foreach ($issueNumber in @(2, 3)) {
    $body = gh api "repos/$Repository/issues/$issueNumber" --jq .body
    if ($LASTEXITCODE -ne 0) { throw "Unable to read issue #$issueNumber; refusing to prune run history." }
    foreach ($match in [regex]::Matches(($body -join "`n"), "/actions/runs/(\d+)")) {
        [void]$pinned.Add($match.Groups[1].Value)
    }
}

$pagesJson = gh api --paginate --slurp "repos/$Repository/actions/runs?branch=$Branch&per_page=100"
if ($LASTEXITCODE -ne 0) { throw "Unable to list workflow runs." }
$pages = $pagesJson | ConvertFrom-Json
$runs = @($pages | ForEach-Object { $_.workflow_runs })
$completed = @($runs | Where-Object { $_.status -eq "completed" })
$delete = @()
foreach ($group in ($completed | Group-Object -Property path)) {
    $ordered = @($group.Group | Sort-Object -Property created_at -Descending)
    if ($ordered.Count -gt $KeepPerWorkflow) {
        $delete += $ordered | Select-Object -Skip $KeepPerWorkflow | Where-Object {
            -not $pinned.Contains([string]$_.id)
        }
    }
}

Write-Host ("Found {0} runs for branch; {1} completed, {2} active; {3} run IDs pinned from docs/issues." -f $runs.Count, $completed.Count, ($runs.Count - $completed.Count), $pinned.Count)
Write-Host ("Selected {0} old completed runs for deletion." -f $delete.Count)
$delete | Group-Object -Property name | Sort-Object Name | ForEach-Object {
    Write-Host ("  {0}: {1} runs" -f $_.Name, $_.Count)
}
Write-Host "Complete selected run list (review every ID before any deletion):"
$delete | Sort-Object -Property created_at | ForEach-Object {
    Write-Host ("  id={0} workflow={1} path={2} created={3} conclusion={4}" -f $_.id, $_.name, $_.path, $_.created_at, $_.conclusion)
}

if (-not $Apply) {
    Write-Host "Nothing was deleted. Review the selection, then rerun with -Apply."
    exit 0
}
$confirmation = Read-Host "Deleting a run also deletes its logs and remaining artifacts. Type DELETE to continue"
if ($confirmation -cne "DELETE") {
    Write-Host "Confirmation did not match. Nothing was deleted."
    exit 1
}

$done = 0
foreach ($run in $delete) {
    gh api --method DELETE "repos/$Repository/actions/runs/$($run.id)" | Out-Null
    if ($LASTEXITCODE -ne 0) {
        Write-Warning "Deletion failed for run $($run.id); continuing."
        continue
    }
    $done++
    if (($done % 25) -eq 0) { Write-Host ("Deleted {0}/{1}" -f $done, $delete.Count) }
}
Write-Host ("Deletion requests completed: {0}/{1}" -f $done, $delete.Count)
