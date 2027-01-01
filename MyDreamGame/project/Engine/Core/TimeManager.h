#pragma once
#include <chrono>

/// <summary>
/// フレーム間の経過時間（デルタタイム）とタイムスケールを管理するシングルトン
/// </summary>
class TimeManager {
public:
    static TimeManager &GetInstance() {
        static TimeManager instance;
        return instance;
    }

    TimeManager(const TimeManager &) = delete;
    TimeManager &operator=(const TimeManager &) = delete;
    TimeManager(TimeManager &&) = delete;
    TimeManager &operator=(TimeManager &&) = delete;

    /// <summary>
    /// 基準時刻とタイムスケール（1.0）を初期化する
    /// </summary>
    void Initialize() {
        referenceTime_ = std::chrono::steady_clock::now();
        timeScale_ = 1.0f; // タイムスケールを初期化
        deltaTime_ = 0.0f;
        unscaledDeltaTime_ = 0.0f;
    }

    /// <summary>
    /// 毎フレーム呼び出し、前フレームからの経過時間（秒）を更新する
    /// </summary>
    void Update() {
        auto currentTime = std::chrono::steady_clock::now();
        // 生のデルタタイムを計算
        float rawDeltaTime = std::chrono::duration<float>(currentTime - referenceTime_).count();
        referenceTime_ = currentTime;

        // タイムスケールを適用したデルタタイムを計算
        if (useFixedTimeStep_) {
            // TASやリプレイの完全な再現性を保つため、固定フレームレート(60FPS)で更新する
            unscaledDeltaTime_ = 1.0f / 60.0f;
            deltaTime_ = unscaledDeltaTime_ * timeScale_;
        } else {
            unscaledDeltaTime_ = rawDeltaTime;
            deltaTime_ = rawDeltaTime * timeScale_;
        }
    }

    /// <summary>
    /// タイムスケール適用済みの経過時間を取得する（秒）
    /// </summary>
    float GetDeltaTime() const {
        return deltaTime_;
    }

    /// <summary>
    /// タイムスケール非適用の経過時間を取得する（秒、フェードやUIアニメーション用）
    /// </summary>
    float GetUnscaledDeltaTime() const {
        return unscaledDeltaTime_;
    }

    /// <summary>
    /// 時間の進み具合の倍率を設定する（1.0で等倍、0.0で一時停止）
    /// </summary>
    void SetTimeScale(float scale) {
        timeScale_ = scale;
    }

    float GetTimeScale() const {
        return timeScale_;
    }

    /// <summary>
    /// 固定時間ステップ（1/60秒）モードの有効・無効を切り替える
    /// </summary>
    void SetUseFixedTimeStep(bool enable) {
        useFixedTimeStep_ = enable;
    }
    bool IsFixedTimeStep() const {
        return useFixedTimeStep_;
    }

private:
    TimeManager() = default;
    ~TimeManager() = default;

    // 前フレーム計測時の基準タイムポイント
    std::chrono::steady_clock::time_point referenceTime_;
    // タイムスケール適用済みのデルタタイム（秒）
    float deltaTime_ = 0.0f;
    // タイムスケール非適用のデルタタイム（秒）
    float unscaledDeltaTime_ = 0.0f;
    // 時間の倍率（1.0で等倍）
    float timeScale_ = 1.0f;
    // 固定フレームレート（60FPS相当）を使用するかのフラグ（リプレイ完全同期のためデフォルトでON）
    bool useFixedTimeStep_ = true;
};