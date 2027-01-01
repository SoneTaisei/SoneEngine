#pragma once
#include "../Player/PlayerInput.h"
#include "../Player/PlayerState.h"
#include <deque>
#include <filesystem>
#include <string>
#include <vector>

class MapChip2D;

/// <summary>
/// リプレイエディターとは独立して、外部のAIツール(AI_tools)と
/// ファイル経由で状態出力・自動操作入力をやり取りするブリッジクラス
/// </summary>
class AutoPlayBridge {
public:
    AutoPlayBridge() = default;
    ~AutoPlayBridge() = default;

    /// <summary>
    /// 毎フレーム更新：状態ファイルの書き出しとAIコマンドの読み取り・入力上書きを行う
    /// </summary>
    /// <param name="state">現在のプレイヤー状態</param>
    /// <param name="map">現在のマップデータ</param>
    /// <param name="inOutInput">AI入力で上書きする入力状態</param>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    void Update(const PlayerState& state, const MapChip2D& map, InputState& inOutInput, float deltaTime);

    /// <summary>
    /// AI自動操作が有効かどうか
    /// </summary>
    bool IsEnabled() const { return isEnabled_; }
    void SetEnabled(bool enabled) { isEnabled_ = enabled; }

    /// <summary>
    /// 自動操作の動作モード
    /// </summary>
    enum class Mode {
        ExternalAI = 0, // 外部スクリプト(ai_command.json)からの操作
        FastBot = 1,    // C++ 60FPS高速オートランナー（壁抜け・バグ検証用）
    };

    /// <summary>
    /// ImGuiデバッグUIの描画
    /// </summary>
    void DisplayImGui();

private:
    /// <summary>
    /// 外部AIから受信した実行中の入力コマンド
    /// </summary>
    struct ActiveCommand {
        // コマンド識別用の連番
        int seq = -1;
        // 横移動入力 (-1.0〜1.0)
        float moveX = 0.0f;
        // 縦移動入力 (-1.0〜1.0)
        float moveY = 0.0f;
        // ジャンプ入力フラグ
        bool jump = false;
        // ダッシュ入力フラグ
        bool dash = false;
        // 壁掴まり入力フラグ
        bool cling = false;
        // コマンドの残り有効時間（秒）
        float remainingSec = 0.0f;
        // コマンド適用初フレームかどうかのフラグ
        bool isFirstFrame = false;
        // コマンド選択理由（デバッグ表示用）
        std::string reason;
    };

    void EnsurePathsInitialized();
    void WriteGameState(const PlayerState& state, const MapChip2D& map);
    std::vector<std::string> BuildLocalMapGrid(const PlayerState& state, const MapChip2D& map) const;
    bool FindNearestGoal(const PlayerState& state, const MapChip2D& map, Vector3& outGoalPos) const;
    bool HasGoalInRoom(const MapChip2D& map, int roomIndex) const;
    std::vector<std::string> DetectRoomExits(const MapChip2D& map, int roomIndex) const;
    void PollAiCommand();
    void ApplyCommandToInput(InputState& inOutInput, float deltaTime);
    void UpdateFastBotInput(const PlayerState& state, const MapChip2D& map, InputState& inOutInput, float deltaTime);
    bool ComputePathToGoal(const PlayerState& state, const MapChip2D& map, Vector3& outWaypointPos);
    void PollBotStrategy();
    void CheckAndLogAnomalies(const PlayerState& state, const MapChip2D& map, const InputState& currentInput, float deltaTime);
    void AppendBugEvent(const std::string& type, const std::string& detail, const PlayerState& state, const MapChip2D& map);
    bool SaveWindowScreenshotJpg(const std::filesystem::path& outPath) const;

    // --- 動作設定・ファイルパス ---
    // AI自動操作の有効フラグ
    bool isEnabled_ = false;
    // 自動操作モード
    Mode mode_ = Mode::FastBot;
    // 出力先パスの初期化済みフラグ
    bool pathsInitialized_ = false;
    // 状態出力先 JSON パス
    std::filesystem::path stateFilePath_;
    // AIコマンド入力元 JSON パス
    std::filesystem::path commandFilePath_;
    // バグ・異常イベント出力先 JSONL パス
    std::filesystem::path bugLogFilePath_;
    // ボット作戦設定 JSON パス
    std::filesystem::path strategyFilePath_;

    // 状態ファイルの書き出し経過タイマー（秒）
    float stateWriteTimer_ = 0.0f;
    // コマンドファイルのポーリング経過タイマー（秒）
    float commandPollTimer_ = 0.0f;
    // 前回読み込んだコマンドファイルの更新時刻
    std::filesystem::file_time_type lastCommandWriteTime_{};
    // コマンドファイルの更新時刻を記録済みか
    bool hasLastCommandWriteTime_ = false;

    // --- 高速ボット制御用ステート ---
    // ボットの進行方向（1.0f: 右, -1.0f: 左）
    float botDirX_ = 1.0f;
    // ジャンプ押し続けタイマー（秒）
    float botJumpHoldTimer_ = 0.0f;
    // スタック回避行動タイマー（秒）
    float botEscapeTimer_ = 0.0f;
    // 移動停滞判定タイマー（秒）
    float botStuckTimer_ = 0.0f;
    // 停滞判定用の前回基準ワールド座標
    Vector3 botLastCheckPos_{};
    // 前回基準ワールド座標を記録済みか
    bool hasBotLastCheckPos_ = false;

    // --- 経路探索キャッシュ ---
    // 経路再計算の経過タイマー（秒）
    float pathRecalcTimer_ = 0.0f;
    // 有効な中間目標地点を保持しているか
    bool hasPathWaypoint_ = false;
    // 現在の中間目標ワールド座標
    Vector3 currentWaypointPos_{};
    // ゴールまでの残り経路ステップ数
    int remainingPathSteps_ = 0;

    // --- AIからの作戦パラメータ（bot_strategy.json） ---
    /// <summary>
    /// ボットが回避・ダッシュ突破を試みるX座標範囲
    /// </summary>
    struct AvoidZone {
        // 回避領域の中心ワールドX座標
        float x = 0.0f;
        // 回避領域の半径（ワールド単位）
        float radius = 2.0f;
        // 回避時にダッシュを使用するか
        bool useDash = true;
    };
    // 作戦ファイルのポーリング経過タイマー（秒）
    float strategyPollTimer_ = 0.0f;
    // 前回読み込んだ作戦ファイルの更新時刻
    std::filesystem::file_time_type lastStrategyWriteTime_{};
    // 作戦ファイルの更新時刻を記録済みか
    bool hasLastStrategyWriteTime_ = false;
    // ジャンプ判定の先読みブロック数
    float jumpLookAheadBlocks_ = 2.0f;
    // 危険物手前でダッシュ回避を許可するか
    bool dashOnHazard_ = true;
    // AI指定の一時進行方向上書き値
    float aiOverrideDirX_ = 0.0f;
    // 進行方向上書きの残り時間（秒）
    float aiOverrideTimer_ = 0.0f;
    // ボットに壁掴まりを許可するか
    bool aiAllowCling_ = true;
    // 回避領域リスト
    std::vector<AvoidZone> avoidZones_;
    // 作戦ファイルから読み込んだメモ文字列
    std::string strategyNote_;

    // --- 異常・壁抜け検知用ステート ---
    /// <summary>
    /// 異常検知用の行動履歴サンプル
    /// </summary>
    struct ActionSample {
        // チップX座標
        int cx = 0;
        // チップY座標
        int cy = 0;
        // 入力ビットマスク
        int actionMask = 0;
    };
    // 前フレームのワールド座標
    Vector3 prevFramePos_{};
    // 前フレームの座標を記録済みか
    bool hasPrevFramePos_ = false;
    // 前フレームで死亡状態だったか
    bool wasDeadLastFrame_ = false;
    // 連続ログ出力を抑えるクールダウンタイマー（秒）
    float anomalyCooldownTimer_ = 0.0f;
    // 座標停滞検知タイマー（秒）
    float anomalyStuckTimer_ = 0.0f;
    // エリア滞留判定の基準ワールド座標
    Vector3 areaAnchorPos_{};
    // エリア滞留基準座標を記録済みか
    bool hasAreaAnchorPos_ = false;
    // 同一エリア内の滞留タイマー（秒）
    float areaStuckTimer_ = 0.0f;
    // 直近の行動サンプル履歴
    std::deque<ActionSample> actionHistory_;
    // 行動サンプル記録間隔タイマー（秒）
    float actionSampleTimer_ = 0.0f;
    // これまでに到達した最短残り経路ステップ数
    int bestRemainingSteps_ = 999999;
    // 経路進捗の停滞タイマー（秒）
    float progressStagnantTimer_ = 0.0f;
    // 前フレームにいたルーム番号
    int lastRoomIndex_ = -1;
    // ステージ内の総ルーム数
    int totalRooms_ = 0;
    // 現在のルーム内にゴールが存在するか
    bool hasGoalInCurrentRoom_ = false;
    // 現在のルームから出られる方向一覧（"left" 等）
    std::vector<std::string> currentRoomExits_;
    // 検出したバグ・異常イベントの累計件数
    int detectedBugCount_ = 0;
    // 直近で検出したバグ・異常の説明
    std::string lastDetectedBug_;

    // 現在実行中の外部AIコマンド
    ActiveCommand activeCommand_{};
    // 直近のファイル入出力エラーメッセージ
    std::string lastError_;
};
