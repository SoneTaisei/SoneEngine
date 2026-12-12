param(
    [string]$ApiUrl = "http://localhost:1235/v1/chat/completions",
    [string]$Model = "qwen2.5-vl-7b-instruct"
)

[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$ErrorActionPreference = "Stop"

function Resolve-VisionModelId {
    param([string]$ChatApiUrl, [string]$DefaultModel)
    try {
        $modelsUrl = $ChatApiUrl -replace '/chat/completions$', '/models'
        $req = [System.Net.HttpWebRequest]::Create($modelsUrl)
        $req.Method = "GET"
        $req.KeepAlive = $false
        $req.Timeout = 5000
        $resp = $req.GetResponse()
        $reader = New-Object System.IO.StreamReader($resp.GetResponseStream(), [System.Text.Encoding]::UTF8)
        $json = $reader.ReadToEnd() | ConvertFrom-Json
        $reader.Close()
        $resp.Close()

        if ($null -ne $json.data) {
            foreach ($m in $json.data) {
                if ($m.id -match 'vl|vision|gemma-3|minicpm') {
                    return [string]$m.id
                }
            }
        }
    } catch {
        # フォールバックでデフォルト名を使用
    }
    return $DefaultModel
}

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$runtimeDir = Join-Path $scriptDir "runtime"
$bugLogFile = Join-Path $runtimeDir "bug_events.jsonl"
$reportFile = Join-Path $runtimeDir "debug_report.md"
$strategyFile = Join-Path $runtimeDir "bot_strategy.json"
$strategyTmpFile = Join-Path $runtimeDir "bot_strategy.json.tmp"
$screenshotPath = Join-Path $runtimeDir "last_screenshot.jpg"

if (-not (Test-Path $runtimeDir)) {
    New-Item -ItemType Directory -Path $runtimeDir | Out-Null
}

$resolvedModel = Resolve-VisionModelId -ChatApiUrl $ApiUrl -DefaultModel $Model

Write-Host "==============================================" -ForegroundColor Cyan
Write-Host " [ローカルAI 自動バグ分析ツール (Vision対応)]" -ForegroundColor Cyan
Write-Host " API    : $ApiUrl"
Write-Host " Model  : $resolvedModel"
Write-Host " 監視   : $bugLogFile"
Write-Host " 画面   : $screenshotPath"
Write-Host " レポート: $reportFile"
Write-Host "==============================================" -ForegroundColor Cyan
Write-Host "ゲーム側で '高速ボット (60FPS自動探索)' を有効にしてください。"
Write-Host "異常や詰まりを検知すると、自動でゲーム画面を撮影してAIが分析・作戦更新します。`n"

$processedLines = 0
if (Test-Path $bugLogFile) {
    $existing = Get-Content -Path $bugLogFile -Encoding UTF8
    if ($null -ne $existing) {
        $processedLines = @($existing).Count
    }
    Write-Host "[Info] 既存のログ $processedLines 件をスキップし、新規イベントを待機します。`n" -ForegroundColor DarkGray
}

$systemPrompt = @"
あなたはC++自作2Dアクションゲームエンジンのデバッグ＆攻略コーチAIです。
ゲームから検出されたイベント（JSON形式・周囲の地形localMap）と、その瞬間のゲーム画面スクリーンショットが渡されます。
画面の見た目（キャラクターの位置、壁・足場・トゲ・隙間の配置）と数値データの両方を見て判断してください。

※このゲームは複数の部屋（currentRoomIndex / totalRooms）に分かれています。
- "hasGoalInCurrentRoom" が false の場合、この部屋にはゴールがないため、まず出口（壁の切れ目や通路）を通って「次の部屋」へ進む必要があります。
- "hasGoalInCurrentRoom" が true の場合、この部屋の中にゴールがあります。

イベントが WALL_PENETRATION / TUNNELING_OR_WARP / OUT_OF_BOUNDS / NAN_POSITION などのバグの場合：
1. 画面上とデータ上の現象の要約（実際に壁に埋まっているか等）
2. 考えられる原因（速度過多による貫通、衝突解決順序、判定抜け等）
3. C++コード上で確認すべきポイント（PlayerPhysics / PlayerCollisionSolver など）
を日本語で回答してください。

イベントが PLAYER_DEATH または STUCK_ON_WALL または STUCK_IN_AREA または ACTION_LOOP の場合：
画面を見て「どこで詰まっている／死んでいるか」を分析し、ボットが次回抜け出すための作戦JSONを回答の末尾に必ず1つだけ ```json ... ``` で出力してください。
フォーマット例：
```json
{
  "preferredDirX": 1.0,
  "overrideSec": 1.5,
  "allowCling": false,
  "jumpLookAheadBlocks": 3.0,
  "dashOnHazard": true,
  "avoidX": 7.5,
  "avoidRadius": 1.2,
  "useDash": true,
  "note": "左壁に張り付いているため壁つかみを禁止して右方向へ1.5秒進ませる"
}
```
- preferredDirX: 1.0(右へ進む), -1.0(左へ進む), 0.0(自動)
- overrideSec: preferredDirXを強制適用する秒数(0.0〜3.0)
- allowCling: 壁つかみを許可するか(壁に張り付いてループしているときはfalse)
※ avoidX には危険箇所や詰まり箇所の少し手前のX座標、avoidRadius は 0.8〜1.5 程度を指定してください。true/falseは必ず小文字にしてください。
"@

$avoidZones = New-Object System.Collections.Generic.List[hashtable]

while ($true) {
    if (-not (Test-Path $bugLogFile)) {
        Start-Sleep -Milliseconds 500
        continue
    }

    $lines = @(Get-Content -Path $bugLogFile -Encoding UTF8)
    if ($lines.Count -le $processedLines) {
        Start-Sleep -Milliseconds 500
        continue
    }

    for ($i = $processedLines; $i -lt $lines.Count; $i++) {
        $line = $lines[$i]
        if ([string]::IsNullOrWhiteSpace($line)) {
            continue
        }

        try {
            $ev = $line | ConvertFrom-Json
            Write-Host ("`n[異常検知 #{0}] {1} | Pos=({2:F2}, {3:F2})" -f `
                ($i + 1), $ev.type, $ev.position[0], $ev.position[1]) -ForegroundColor Yellow

            $imgBase64 = $null
            if (Test-Path $screenshotPath) {
                try {
                    $imgBytes = [System.IO.File]::ReadAllBytes($screenshotPath)
                    $imgBase64 = [Convert]::ToBase64String($imgBytes)
                } catch {
                    $imgBase64 = $null
                }
            }
            if ($null -ne $imgBase64) {
                Write-Host "[Vision] ゲーム画面画像を読み込みました -> AIへ送信中..." -ForegroundColor DarkCyan
                $userContent = @(
                    @{ type = "text"; text = "以下のバグ/詰まりイベントと現在のゲーム画面を分析してください:`n$line" },
                    @{ type = "image_url"; image_url = @{ url = "data:image/jpeg;base64,$imgBase64" } }
                )
            } else {
                Write-Host "[Vision] 画像ファイル未生成のためテキストのみで送信します" -ForegroundColor DarkYellow
                $userContent = "以下のバグイベントを分析してください:`n$line"
            }

            $bodyObj = @{
                model = $resolvedModel
                temperature = 0.3
                max_tokens = 450
                messages = @(
                    @{ role = "system"; content = $systemPrompt },
                    @{ role = "user"; content = $userContent }
                )
            }
            $bodyJson = $bodyObj | ConvertTo-Json -Depth 8
            $utf8Bytes = [System.Text.Encoding]::UTF8.GetBytes($bodyJson)

            $req = [System.Net.HttpWebRequest]::Create($ApiUrl)
            $req.Method = "POST"
            $req.ContentType = "application/json; charset=utf-8"
            $req.KeepAlive = $false
            $req.Timeout = 60000
            $req.ReadWriteTimeout = 60000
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
            $analysis = $response.choices[0].message.content

            Write-Host "----- AI原因分析 (Vision) -----" -ForegroundColor Green
            Write-Host $analysis
            Write-Host "-------------------------------`n" -ForegroundColor Green

            if (($ev.type -eq "PLAYER_DEATH" -or $ev.type -eq "STUCK_ON_WALL" -or $ev.type -eq "STUCK_IN_AREA" -or $ev.type -eq "ACTION_LOOP") -and ($analysis -match '(?s)\{.*\}')) {
                try {
                    $stratJsonStr = $Matches[0] -replace ':\s*True\b', ': true' -replace ':\s*False\b', ': false' -replace ':\s*None\b', ': null'
                    $stratObj = $stratJsonStr | ConvertFrom-Json

                    $rawAvoidX = if ($null -ne $stratObj.avoidX) { [double]$stratObj.avoidX } else { ([double]$ev.position[0] - 1.5) }
                    # 左端壁際や極端な位置への暴発を防ぐため現在位置の近くへクランプ
                    $posX = [double]$ev.position[0]
                    $avoidX = [Math]::Max(4.5, [Math]::Min($posX + 2.0, [Math]::Max($posX - 3.0, $rawAvoidX)))
                    $avoidRadius = if ($null -ne $stratObj.avoidRadius) { [Math]::Min(1.5, [Math]::Max(0.6, [double]$stratObj.avoidRadius)) } else { 1.2 }
                    $useDash = $true

                    $updated = $false
                    for ($z = 0; $z -lt $avoidZones.Count; $z++) {
                        if ([Math]::Abs($avoidZones[$z].x - $avoidX) -lt 2.0) {
                            $avoidZones[$z].radius = [Math]::Min(1.5, $avoidZones[$z].radius + 0.2)
                            $avoidZones[$z].useDash = $useDash
                            $updated = $true
                            break
                        }
                    }
                    if (-not $updated) {
                        $avoidZones.Add(@{ x = $avoidX; radius = $avoidRadius; useDash = $useDash })
                        if ($avoidZones.Count -gt 12) { $avoidZones.RemoveAt(0) }
                    }

                    $outStrategy = [ordered]@{
                        preferredDirX = if ($null -ne $stratObj.preferredDirX) { [double]$stratObj.preferredDirX } else { 0.0 }
                        overrideSec = if ($null -ne $stratObj.overrideSec) { [double]$stratObj.overrideSec } else { 0.0 }
                        allowCling = if ($null -ne $stratObj.allowCling) { [bool]$stratObj.allowCling } else { $true }
                        jumpLookAheadBlocks = if ($null -ne $stratObj.jumpLookAheadBlocks) { [double]$stratObj.jumpLookAheadBlocks } else { 3.0 }
                        dashOnHazard = $true
                        avoidZones = $avoidZones.ToArray()
                        note = if ($null -ne $stratObj.note) { [string]$stratObj.note } else { "AI作戦更新" }
                    }
                    $outStrategyJson = $outStrategy | ConvertTo-Json -Depth 4
                    [System.IO.File]::WriteAllText($strategyTmpFile, $outStrategyJson, (New-Object System.Text.UTF8Encoding($false)))
                    Move-Item -Path $strategyTmpFile -Destination $strategyFile -Force
                    Write-Host ("[AI作戦更新] bot_strategy.json を更新しました: {0}" -f $outStrategy.note) -ForegroundColor Cyan
                } catch {
                    Write-Host ("[Warn] 作戦JSONの反映をスキップ: {0}" -f $_.Exception.Message) -ForegroundColor DarkYellow
                }
            }

            $nowStr = (Get-Date).ToString("yyyy-MM-dd HH:mm:ss")
            $mdEntry = @"
## [$nowStr] $($ev.type)
- **詳細**: $($ev.detail)
- **座標**: ($($ev.position[0]), $($ev.position[1])) / **速度**: ($($ev.velocity[0]), $($ev.velocity[1]))

$analysis

---

"@
            [System.IO.File]::AppendAllText($reportFile, $mdEntry, (New-Object System.Text.UTF8Encoding($false)))
        } catch {
            Write-Host "[Error] バグ分析中にエラー: $($_.Exception.Message)" -ForegroundColor Red
        }
    }

    $processedLines = $lines.Count
    Start-Sleep -Milliseconds 500
}
