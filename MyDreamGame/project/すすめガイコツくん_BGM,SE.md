# サウンド（BGM / SE）実装タスク一覧

現在のプロジェクト構成（`Engine/Resource/Audio/AudioManager.h`、各シーン、`Player2D`、`MapChip2D`、各種UI）に基づいた、BGM・SEの素材調達およびプログラム組み込みタスクのチェックリストです。

- **音声ファイルの配置先**: `resources/Sound/`
- **再生基盤**: `AudioManager`（`LoadSound`, `Play`, `PlayBGM`, `StopBGM`, `PauseBGM`, `ResumeBGM`, `PlayLoopSE`, `StopLoopSE` 等）

---

## 1. BGM（シーン・演出・環境音）

| 優先度 | 項目 | 対象シーン / クラス | 素材 | 実装 | 備考・再生仕様 |
| :---: | :--- | :--- | :---: | :---: | :--- |
| 必須 | タイトル画面 BGM | `TitleScene` | [ ] | [ ] | ループ再生（`PlayBGM`）。`OnEnter` で開始、`OnExit` で停止 |
| 必須 | ステージセレクト BGM | `StageSelectScene` | [ ] | [ ] | ループ再生（`PlayBGM`） |
| 必須 | ゲームプレイ BGM（ステージ1〜3） | `GameScene` | [ ] | [ ] | `stage_config.txt` の3ステージ分（共通1曲 or ステージ別） |
| 必須 | ポーズ中の BGM 制御 | `GamePauseState` | - | [ ] | `PauseBGM` / `ResumeBGM`、または音量を下げる制御 |
| 必須 | ステージクリア ジングル | `GameClearState` | [ ] | [ ] | 単発再生（`Play` または `loop=false`）。プレイ中BGMは停止 |
| 任意 | 環境音（風・吹雪アンビエント） | `SnowParticle` / `WindParticle` | [ ] | [ ] | `PlayLoopSE` 等で控えめに常時再生 |

---

## 2. SE：プレイヤーアクション（`Player2D` / `PlayerState.h`）

| 優先度 | 項目 | トリガー / 状態 | 素材 | 実装 | 備考・再生仕様 |
| :---: | :--- | :--- | :---: | :---: | :--- |
| 必須 | 足音（地上移動） | 地上での移動中 | [ ] | [ ] | 一定間隔で単発再生、または `PlayLoopSE` |
| 必須 | ジャンプ音 | 通常ジャンプ開始時 | [ ] | [ ] | 単発再生 |
| 必須 | 着地音 | 接地時 / 崖登り着地時 | [ ] | [ ] | 単発再生 |
| 必須 | ダッシュ音 | 地上・空中ダッシュ発動時 | [ ] | [ ] | 単発再生 |
| 必須 | 壁キック（壁ジャンプ）音 | `wallJumpTimer_` 発生時 | [ ] | [ ] | 単発再生 |
| 推奨 | 壁掴み音 | `isWallClinging_` 開始時 | [ ] | [ ] | 単発再生 |
| 推奨 | 壁登り音 | `climbingUpTimer_` / 上下移動時 | [ ] | [ ] | 一定間隔で単発再生、またはループ |
| 推奨 | 壁スライディング音 | `isWallSliding_` 中 | [ ] | [ ] | `PlayLoopSE`（離れたら即 `StopLoopSE`） |
| 推奨 | ツタ掴み / ツタ登り音 | `isGrabbingVine_` 時 | [ ] | [ ] | 掴み瞬間＋移動間隔で再生 |
| 推奨 | スタミナ低下警告 / 切れ音 | `StaminaHUD` 点滅 / `isExhausted_` | [ ] | [ ] | 点滅開始やスタミナ切れ時に警告音 |
| 必須 | 死亡音（障害物接触 / 落下死） | `PlayerDeadState` | [ ] | [ ] | 単発再生。再生と同時にループSEを停止 |
| 必須 | リスポーン音 | `PlayerRespawnState` | [ ] | [ ] | 単発再生 |

---

## 3. SE：ギミック・オブジェクト（`MapChip2D.h`）

| 優先度 | 項目 | 対象ブロック / クラス | 素材 | 実装 | 備考・再生仕様 |
| :---: | :--- | :--- | :---: | :---: | :--- |
| 必須 | コイン取得音 | `CoinBlock` / `CoinEffect` | [ ] | [ ] | 単発再生 |
| 必須 | ダッシュ回復クリスタル取得音 | `DashRecovery` | [ ] | [ ] | 単発再生 |
| 推奨 | ダッシュ回復クリスタル復活音 | `DashRecovery` | [ ] | [ ] | 再出現タイミングがある場合 |
| 必須 | 破壊可能ブロック破壊音 | `BreakableBlock` | [ ] | [ ] | ダッシュ破壊時に単発再生 |
| 必須 | ジャンプ台（ばね）作動音 | `JumpBlock` | [ ] | [ ] | バウンド時に単発再生 |
| 任意 | 動く足場（リフト）駆動音 | `LiftBlock` / `RailBlock` | [ ] | [ ] | 作動時や近接時のループ音（必要に応じて） |
| 推奨 | チェックポイント / ルーム切替音 | `kRoomRespawn` / ルーム遷移 | [ ] | [ ] | 更新時のみ単発再生 |
| 必須 | ゴール到達音 | `GoalBlock` / `PlayerGoalState` | [ ] | [ ] | 紙吹雪演出等と合わせた単発再生 |
| 任意 | 危険ブロック / 敵接触音 | `DeathBlock` / `DustBlock` / `PatrolEnemyBlock` | [ ] | [ ] | 死亡音と分ける場合のみ用意 |

---

## 4. SE：UI・システム操作

| 優先度 | 項目 | 対象UI / シーン | 素材 | 実装 | 備考・再生仕様 |
| :---: | :--- | :--- | :---: | :---: | :--- |
| 必須 | タイトル：スタート決定音 | `TitleScene` | [ ] | [ ] | 決定入力時 |
| 必須 | ステージセレクト：カーソル移動音 | `StageSelectScene` | [ ] | [ ] | 左右切り替え入力時 |
| 必須 | ステージセレクト：ステージ決定音 | `StageSelectScene` | [ ] | [ ] | ステージ決定入力時 |
| 必須 | 開始演出：Ready 音 / Go! 音 | `ReadyGoUI` | [ ] | [ ] | Ready表示時・Go切り替え時 |
| 必須 | ポーズ：開く音 / 閉じる音 | `PauseMenu` | [ ] | [ ] | ポーズ遷移時・復帰時 |
| 必須 | ポーズ：カーソル移動 / 決定音 | `PauseMenu` | [ ] | [ ] | 「つづける」「セレクトに戻る」選択時 |
| 推奨 | クリア画面：表示 / 戻る決定音 | `ClearUI` | [ ] | [ ] | クリアUI表示時・遷移入力時 |

---

## 5. 基盤・共通実装タスク

- [ ] **音声リソースの整理と事前ロード**
  - `resources/Sound/` 配下にサブフォルダ（`BGM/`, `SE/` 等）を決めて配置し、起動時または各シーンの `Initialize` で `AudioManager::LoadSound` を呼ぶ
- [ ] **シーン遷移時の確実な停止処理**
  - 各シーンの `OnExit` で `AudioManager::StopAllBGM()` / `AudioManager::StopAllLoopSE()` を呼び、音残り・二重再生を防ぐ
- [ ] **プレイヤー状態遷移時のループSE停止**
  - 死亡（`PlayerDeadState`）・ゴール（`PlayerGoalState`）・ポーズ（`GamePauseState`）移行時に、足音や壁スライディング音などのループSEを確実に停止する
- [ ] **音量バランスの調整と定数化**
  - BGM / プレイヤーSE / ギミックSE / UI SE のデフォルト音量バランスを調整する
