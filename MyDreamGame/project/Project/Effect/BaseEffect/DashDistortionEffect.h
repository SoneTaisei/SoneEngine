#pragma once
#include "Effect/BaseEffect.h"
#include "Core/Utility/Structs.h"
#include <vector>

/// <summary>
/// ダッシュ時の画面空間歪み（ショックウェーブ）設定
/// </summary>
struct DashDistortionConfig {
    bool enabled = true;
    bool followPlayer = true;
    float duration = 0.28f;
    float startRadius = 0.03f;
    float endRadius = 0.24f;
    float thickness = 0.07f;
    float strength = 0.035f;
};

/// <summary>
/// プレイヤーのダッシュ時に周囲を歪ませるポストプロセス制御クラス
/// </summary>
class DashDistortionEffect : public BaseEffect {
public:
    DashDistortionEffect() = default;
    ~DashDistortionEffect() override;

    void Update(float deltaTime) override;
    void Draw() override;
    void Reset() override;

    /// <summary>
    /// 指定ワールド座標を中心にダッシュ歪みを発生させる
    /// </summary>
    void Trigger(const Vector3& worldPosition, const DashDistortionConfig& config);

    /// <summary>
    /// 追従モード用の最新プレイヤーワールド座標を更新する
    /// </summary>
    void SetPlayerPosition(const Vector3& worldPosition) { currentPlayerPos_ = worldPosition; }

private:
    struct ActiveWave {
        Vector3 worldOrigin = {0.0f, 0.0f, 0.0f};
        float timer = 0.0f;
        float duration = 0.28f;
        float startRadius = 0.03f;
        float endRadius = 0.24f;
        float thickness = 0.07f;
        float strength = 0.035f;
        bool followPlayer = true;
    };

    static bool WorldToUV(const Vector3& worldPos, const Matrix4x4& viewProj, float& outU, float& outV);

    std::vector<ActiveWave> waves_;
    Vector3 currentPlayerPos_ = {0.0f, 0.0f, 0.0f};
};
