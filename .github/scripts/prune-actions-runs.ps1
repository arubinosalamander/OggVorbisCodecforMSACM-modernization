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

# GitHub's list-workflow-runs endpoint caps a single query at 1,000 results.
# Split oversized created-date ranges recursively so older history is not silently omitted.
$script:allRunsById = @{}
$script:runQueryCount = 0
function Add-RunRange {
    param(
        [DateTime]$StartUtc,
        [DateTime]$EndUtc
    )
    $startText = $StartUtc.ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
    $endText = $EndUtc.ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
    $createdRange = [uri]::EscapeDataString("$startText..$endText")
    $url = "repos/$Repository/actions/runs?branch=$Branch&per_page=100&created=$createdRange"
    # Read only page one first. If the range exceeds the endpoint's 1,000-run
    # cap, split before requesting the remaining pages.
    $firstJson = gh api $url
    if ($LASTEXITCODE -ne 0) { throw "Unable to inspect workflow runs for created range $startText..$endText." }
    $first = $firstJson | ConvertFrom-Json
    $total = [int]$first.total_count
    $script:runQueryCount++
    if ($total -gt 1000) {
        $spanTicks = $EndUtc.Ticks - $StartUtc.Ticks
        if ($spanTicks -le [TimeSpan]::TicksPerSecond) {
            throw "More than 1,000 runs share a one-second creation window; refusing an incomplete history audit."
        }
        $mid = $StartUtc.AddTicks([long]($spanTicks / 2))
        Add-RunRange -StartUtc $StartUtc -EndUtc $mid
        Add-RunRange -StartUtc $mid -EndUtc $EndUtc
        return
    }
    $pagesJson = gh api --paginate --slurp $url
    if ($LASTEXITCODE -ne 0) { throw "Unable to retrieve workflow runs for created range $startText..$endText." }
    $pages = @($pagesJson | ConvertFrom-Json)
    $rangeRuns = @($pages | ForEach-Object { $_.workflow_runs } | Where-Object {
        [DateTime]::Parse($_.created_at).ToUniversalTime() -le $script:historyEnd
    })
    if ($rangeRuns.Count -ne $total) {
        throw "Incomplete history range ${startText}..${endText}: expected $total runs, retrieved $($rangeRuns.Count)."
    }
    foreach ($run in $rangeRuns) {
        $script:allRunsById[[string]$run.id] = $run
    }
}

$historyStart = [DateTime]::Parse("1970-01-01T00:00:00Z").ToUniversalTime()
# Freeze a stable snapshot before pagination; ignore runs created while the audit is executing.
$script:historyEnd = [DateTime]::UtcNow.AddSeconds(-10)
$historyEnd = $script:historyEnd
Write-Host ("History snapshot cutoff (UTC): {0}" -f $historyEnd.ToString("yyyy-MM-ddTHH:mm:ssZ"))
Add-RunRange -StartUtc $historyStart -EndUtc $historyEnd
$runs = @($script:allRunsById.Values)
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

Write-Host ("Found {0} runs for branch across {1} date-range queries; {2} completed, {3} active; {4} run IDs pinned from docs/issues." -f $runs.Count, $script:runQueryCount, $completed.Count, ($runs.Count - $completed.Count), $pinned.Count)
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
