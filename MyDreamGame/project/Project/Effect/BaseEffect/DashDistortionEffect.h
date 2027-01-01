#pragma once
#include "Effect/BaseEffect.h"
#include "Core/Utility/Structs.h"
#include <vector>

/// <summary>
/// ダッシュ時の画面空間歪み（ショックウェーブ）設定
/// </summary>
struct DashDistortionConfig {
    // 歪みエフェクトを有効にするか
    bool enabled = true;
    // 歪みの中心をプレイヤーの最新座標に追従させるか
    bool followPlayer = true;
    // 歪みの継続時間（秒）
    float duration = 0.28f;
    // 開始時の波紋半径（UV空間、0.0〜1.0基準）
    float startRadius = 0.03f;
    // 終了時の波紋半径（UV空間、0.0〜1.0基準）
    float endRadius = 0.24f;
    // 波紋リングの太さ（UV空間）
    float thickness = 0.07f;
    // UV歪みの最大強度
    float strength = 0.035f;
};

/// <summary>
/// プレイヤーのダッシュ時に周囲を歪ませるポストプロセス制御クラス
/// </summary>
class DashDistortionEffect : public BaseEffect {
public:
    DashDistortionEffect() = default;
    ~DashDistortionEffect() override;

    /// <summary>
    /// 再生中の歪み波紋の経過時間を進め、寿命切れを削除する
    /// </summary>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    void Update(float deltaTime) override;

    /// <summary>
    /// アクティブな歪みパラメータをスクリーンUVへ変換しGPU定数バッファへ書き込む
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 全波紋を消去し、GPU側の歪みパラメータもクリアする
    /// </summary>
    void Reset() override;

    /// <summary>
    /// 指定ワールド座標を中心にダッシュ歪みを発生させる
    /// </summary>
    /// <param name="worldPosition">発生中心のワールド座標</param>
    /// <param name="config">波紋の半径・時間・強度などの設定</param>
    void Trigger(const Vector3& worldPosition, const DashDistortionConfig& config);

    /// <summary>
    /// 追従モード用の最新プレイヤーワールド座標を更新する
    /// </summary>
    /// <param name="worldPosition">最新のプレイヤー位置（ワールド座標）</param>
    void SetPlayerPosition(const Vector3& worldPosition) { currentPlayerPos_ = worldPosition; }

private:
    /// <summary>
    /// 発生中の1つの歪み波紋パラメータを保持する構造体
    /// </summary>
    struct ActiveWave {
        // 発生時の原点（ワールド座標）
        Vector3 worldOrigin = {0.0f, 0.0f, 0.0f};
        // 発生からの経過時間（秒）
        float timer = 0.0f;
        // 波紋の継続時間（秒）
        float duration = 0.28f;
        // 開始時の波紋半径（UV空間）
        float startRadius = 0.03f;
        // 終了時の波紋半径（UV空間）
        float endRadius = 0.24f;
        // 波紋リングの太さ（UV空間）
        float thickness = 0.07f;
        // UV歪みの初期強度
        float strength = 0.035f;
        // プレイヤー座標へ追従するか
        bool followPlayer = true;
    };

    // ワールド座標をスクリーンUV座標（0.0〜1.0）へ変換する（カメラ背後時はfalse）
    static bool WorldToUV(const Vector3& worldPos, const Matrix4x4& viewProj, float& outU, float& outV);

    // 現在再生中の歪み波紋リスト
    std::vector<ActiveWave> waves_;
    // 追従モードで参照する最新のプレイヤー座標（ワールド座標）
    Vector3 currentPlayerPos_ = {0.0f, 0.0f, 0.0f};
};
