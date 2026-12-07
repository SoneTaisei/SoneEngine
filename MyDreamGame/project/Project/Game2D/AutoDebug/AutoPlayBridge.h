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
    void Update(const PlayerState& state, const MapChip2D& map, InputState& inOutInput, float deltaTime);

    /// <summary>
    /// AI自動操作が有効かどうか
    /// </summary>
    bool IsEnabled() const { return isEnabled_; }
    void SetEnabled(bool enabled) { isEnabled_ = enabled; }

    enum class Mode {
        ExternalAI = 0, // 外部スクリプト(ai_command.json)からの操作
        FastBot = 1,    // C++ 60FPS高速オートランナー（壁抜け・バグ検証用）
    };

    /// <summary>
    /// ImGuiデバッグUIの描画
    /// </summary>
    void DisplayImGui();

private:
    struct ActiveCommand {
        int seq = -1;
        float moveX = 0.0f;
        float moveY = 0.0f;
        bool jump = false;
        bool dash = false;
        bool cling = false;
        float remainingSec = 0.0f;
        bool isFirstFrame = false;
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

    bool isEnabled_ = false;
    Mode mode_ = Mode::FastBot;
    bool pathsInitialized_ = false;
    std::filesystem::path stateFilePath_;
    std::filesystem::path commandFilePath_;
    std::filesystem::path bugLogFilePath_;
    std::filesystem::path strategyFilePath_;

    float stateWriteTimer_ = 0.0f;
    float commandPollTimer_ = 0.0f;
    std::filesystem::file_time_type lastCommandWriteTime_{};
    bool hasLastCommandWriteTime_ = false;

    // 高速ボット制御用ステート
    float botDirX_ = 1.0f;
    float botJumpHoldTimer_ = 0.0f;
    float botEscapeTimer_ = 0.0f;
    float botStuckTimer_ = 0.0f;
    Vector3 botLastCheckPos_{};
    bool hasBotLastCheckPos_ = false;

    // 経路探索キャッシュ
    float pathRecalcTimer_ = 0.0f;
    bool hasPathWaypoint_ = false;
    Vector3 currentWaypointPos_{};
    int remainingPathSteps_ = 0;

    // AIからの作戦パラメータ（bot_strategy.json）
    struct AvoidZone {
        float x = 0.0f;
        float radius = 2.0f;
        bool useDash = true;
    };
    float strategyPollTimer_ = 0.0f;
    std::filesystem::file_time_type lastStrategyWriteTime_{};
    bool hasLastStrategyWriteTime_ = false;
    float jumpLookAheadBlocks_ = 2.0f;
    bool dashOnHazard_ = true;
    float aiOverrideDirX_ = 0.0f;
    float aiOverrideTimer_ = 0.0f;
    bool aiAllowCling_ = true;
    std::vector<AvoidZone> avoidZones_;
    std::string strategyNote_;

    // 異常・壁抜け検知用ステート
    struct ActionSample {
        int cx = 0;
        int cy = 0;
        int actionMask = 0;
    };
    Vector3 prevFramePos_{};
    bool hasPrevFramePos_ = false;
    bool wasDeadLastFrame_ = false;
    float anomalyCooldownTimer_ = 0.0f;
    float anomalyStuckTimer_ = 0.0f;
    Vector3 areaAnchorPos_{};
    bool hasAreaAnchorPos_ = false;
    float areaStuckTimer_ = 0.0f;
    std::deque<ActionSample> actionHistory_;
    float actionSampleTimer_ = 0.0f;
    int bestRemainingSteps_ = 999999;
    float progressStagnantTimer_ = 0.0f;
    int lastRoomIndex_ = -1;
    int totalRooms_ = 0;
    bool hasGoalInCurrentRoom_ = false;
    std::vector<std::string> currentRoomExits_;
    int detectedBugCount_ = 0;
    std::string lastDetectedBug_;

    ActiveCommand activeCommand_{};
    std::string lastError_;
};
