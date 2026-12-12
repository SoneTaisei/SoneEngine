param(
    [string]$ApiUrl = "http://localhost:1235/v1/chat/completions",
    [string]$Model = "qwen2.5-coder-7b-instruct",
    [int]$IntervalMs = 500
)

[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$runtimeDir = Join-Path $scriptDir "runtime"
$stateFile = Join-Path $runtimeDir "game_state.json"
$cmdFile = Join-Path $runtimeDir "ai_command.json"
$cmdTmpFile = Join-Path $runtimeDir "ai_command.json.tmp"

if (-not (Test-Path $runtimeDir)) {
    New-Item -ItemType Directory -Path $runtimeDir | Out-Null
}

Write-Host "==============================================" -ForegroundColor Cyan
Write-Host " [ローカルAI 自動プレイエージェント]" -ForegroundColor Cyan
Write-Host " API   : $ApiUrl"
Write-Host " Model : $Model"
Write-Host " State : $stateFile"
Write-Host "==============================================" -ForegroundColor Cyan
Write-Host "ゲームを起動し、ImGui -> Player2D -> 'AI自動操作 (AutoPlayBridge)' をONにしてください。"
Write-Host "終了するには Ctrl+C を押してください。`n"

$seq = 1
$prevPos = $null
$stuckCount = 0
$lastActionSummary = $null
$history = New-Object System.Collections.Generic.List[string]

$systemPrompt = @"
You are an AI game-playing agent controlling a 2D platformer character. Your PRIMARY GOAL is to reach the Goal ('G').
You receive JSON with:
- "goalDelta": [dx, dy] toward the nearest goal (dx > 0 means goal is RIGHT, dx < 0 means LEFT; dy > 0 means UP).
- "localMap": ASCII grid around the player 'P' (top row = UP, bottom row = DOWN):
  '#' = solid wall/ground, '-' = one-way platform, 'G' = goal, 'X' = hazard/enemy (avoid!), 'J' = jump pad, '.' = empty air.
- "isOnGround", "isTouchingWallLeft", "isTouchingWallRight", "canDash", "stamina".

Rules:
- Move toward goalDelta direction while avoiding 'X' and climbing/jumping over '#' walls.
- If "goalDelta" is not present, explore RIGHT (moveX=1.0) by default.
- NEVER move into a wall you are already touching! If isTouchingWallLeft is true, do NOT set moveX < 0; move RIGHT (moveX=1.0) instead.
- Only use cling=true when climbing a wall toward the goal (not the stage boundary behind you).
- If a '#' wall is blocking your path ahead or a gap/'X' is ahead, jump=true (and dash=true if canDash is true and needed).
- NEVER repeat an action that resulted in "NO MOVEMENT (blocked)" in Recent history. Change strategy.
Reply ONLY with a single valid JSON object (no markdown, no explanation outside JSON) with these exact keys:
- "moveX": number (-1.0 for left, 0.0 for stop, 1.0 for right)
- "moveY": number (-1.0 to 1.0, usually 0.0)
- "jump": boolean (lowercase true or false, NEVER True/False)
- "dash": boolean (lowercase true or false, NEVER True/False)
- "cling": boolean (lowercase true or false, NEVER True/False)
- "durationMs": integer between 200 and 1000
- "reason": short Japanese string explaining why
"@

while ($true) {
    if (-not (Test-Path $stateFile)) {
        Start-Sleep -Milliseconds 500
        continue
    }

    try {
        $stateText = Get-Content -Path $stateFile -Raw -Encoding UTF8
        if ([string]::IsNullOrWhiteSpace($stateText)) {
            Start-Sleep -Milliseconds 200
            continue
        }
        $stateObj = $stateText | ConvertFrom-Json
    } catch {
        Start-Sleep -Milliseconds 200
        continue
    }

    $posX = [double]$stateObj.position[0]
    $posY = [double]$stateObj.position[1]

    if ($stateObj.isGoal -eq $true) {
        Write-Host "[GOAL] ゴールに到達しました！ (Pos=($posX, $posY))" -ForegroundColor Magenta
        Start-Sleep -Milliseconds 1000
        continue
    }

    if ($null -ne $prevPos) {
        $dx = $posX - $prevPos[0]
        $dy = $posY - $prevPos[1]
        $moved = ([Math]::Abs($dx) -ge 0.05) -or ([Math]::Abs($dy) -ge 0.05)

        if (-not $moved) {
            $stuckCount++
        } else {
            $stuckCount = 0
        }

        if ($null -ne $lastActionSummary) {
            $resultStr = if ($moved) { ("moved dx={0:F2}, dy={1:F2}" -f $dx, $dy) } else { "NO MOVEMENT (blocked)" }
            $history.Add("$lastActionSummary -> $resultStr")
            if ($history.Count -gt 4) {
                $history.RemoveAt(0)
            }
        }
    }
    $prevPos = @($posX, $posY)

    $historyText = ""
    if ($history.Count -gt 0) {
        $historyText = "`nRecent action history (oldest to newest):`n- " + ($history -join "`n- ")
    }

    $hint = ""
    if ($stuckCount -ge 2) {
        $hint = "`nWARNING: Stuck for $stuckCount turns! Do NOT just walk into the wall. Try climbing (cling=true, jump=true, moveY=1.0), dash-jumping, or stepping back to get a running start."
    }

    $userPrompt = "Current player state:`n$stateText$historyText$hint"

    $bodyObj = @{
        model = $Model
        temperature = 0.4
        max_tokens = 180
        messages = @(
            @{ role = "system"; content = $systemPrompt },
            @{ role = "user"; content = $userPrompt }
        )
    }
    $bodyJson = $bodyObj | ConvertTo-Json -Depth 5

    try {
        $utf8Bytes = [System.Text.Encoding]::UTF8.GetBytes($bodyJson)
        $req = [System.Net.HttpWebRequest]::Create($ApiUrl)
        $req.Method = "POST"
        $req.ContentType = "application/json; charset=utf-8"
        $req.KeepAlive = $false
        $req.Timeout = 45000
        $req.ReadWriteTimeout = 45000
        $req.ContentLength = $utf8Bytes.Length
        $reqStream = $req.GetRequestStream()
        $reqStream.Write($utf8Bytes, 0, $utf8Bytes.Length)
        $reqStream.Close()

        $resp = $req.GetResponse()
        $reader = New-Object System.IO.StreamReader($resp.GetResponseStream(), [System.Text.Encoding]::UTF8)
        $respText = $reader.ReadToEnd()
        $reader.Close()
        $resp.Close()

        $response = $respText | ConvertFrom-Json
        $content = $response.choices[0].message.content

        if ($content -match '(?s)\{.*\}') {
            $jsonStr = $Matches[0]
            # ローカルLLMがPython風の True/False/None を返した場合にJSON標準の小文字へ補正
            $jsonStr = $jsonStr -replace ':\s*True\b', ': true' -replace ':\s*False\b', ': false' -replace ':\s*None\b', ': null'
            $cmdObj = $jsonStr | ConvertFrom-Json

            $outObj = [ordered]@{
                seq = $seq
                moveX = if ($null -ne $cmdObj.moveX) { [double]$cmdObj.moveX } else { 0.0 }
                moveY = if ($null -ne $cmdObj.moveY) { [double]$cmdObj.moveY } else { 0.0 }
                jump = [bool]$cmdObj.jump
                dash = [bool]$cmdObj.dash
                cling = [bool]$cmdObj.cling
                durationMs = if ($null -ne $cmdObj.durationMs) { [int]$cmdObj.durationMs } else { 500 }
                reason = if ($null -ne $cmdObj.reason) { [string]$cmdObj.reason } else { "" }
            }

            $outJson = $outObj | ConvertTo-Json -Depth 3
            [System.IO.File]::WriteAllText($cmdTmpFile, $outJson, (New-Object System.Text.UTF8Encoding($false)))
            Move-Item -Path $cmdTmpFile -Destination $cmdFile -Force

            Write-Host ("[{0}] Pos=({1:F2}, {2:F2}) -> moveX={3}, jump={4}, dash={5}, {6}ms | {7}" -f `
                $seq, $posX, $posY, $outObj.moveX, $outObj.jump, $outObj.dash, $outObj.durationMs, $outObj.reason) -ForegroundColor Green

            $lastActionSummary = ("moveX={0}, moveY={1}, jump={2}, dash={3}, cling={4}" -f `
                $outObj.moveX, $outObj.moveY, $outObj.jump, $outObj.dash, $outObj.cling)
            $seq++
        } else {
            Write-Host "[Warn] AI応答からJSONを抽出できませんでした: $content" -ForegroundColor Yellow
        }
    } catch {
        Write-Host "[Error] ローカルAI($ApiUrl)への接続または応答処理に失敗しました: $($_.Exception.Message)" -ForegroundColor Red
        Write-Host "        Bionic / LM Studio のローカルAPIサーバーが起動しているか確認してください。" -ForegroundColor DarkYellow
        Start-Sleep -Milliseconds 1500
    }

    Start-Sleep -Milliseconds $IntervalMs
}
