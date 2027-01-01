#pragma once
#include "Graphics/Camera.h"

/// <summary>
/// ゲーム本編用のカメラ（3D透視投影・2D正射影・ターゲット追従・ルーム遷移・画面揺れに対応）
/// </summary>
class GameCamera : public Camera {
public:
    /// <summary>
    /// カメラを初期化し、3D初期位置・姿勢へリセットする
    /// </summary>
    void Initialize(int kClientWidth, int kClientHeight) override;

    /// <summary>
    /// 解像度変更に応じてアスペクト比および正射影ビュー幅を再計算する
    /// </summary>
    void SetResolution(int kClientWidth, int kClientHeight) override;

    /// <summary>
    /// 画面揺れタイマーを進め、ビュー・射影行列を更新する
    /// </summary>
    void Update() override;
    void Update(bool allowInput) override { (void)allowInput; Update(); }

    /// <summary>
    /// 現在の投影モード（透視投影または正射影）に応じて行列を計算し CameraManager へ反映する
    /// </summary>
    void UpdateMatrix() override;

    /// <summary>
    /// カメラを3D透視投影・初期位置へリセットする
    /// </summary>
    void Reset();

    /// <summary>
    /// カメラの画面揺れ（シェイク）を開始する
    /// </summary>
    /// <param name="strength">揺れの最大振幅（ワールド単位）</param>
    /// <param name="duration">揺れの持続時間（秒）</param>
    void Shake(float strength, float duration);

    /// <summary>
    /// 2Dモード用の正射影カメラとして初期化する
    /// </summary>
    /// <param name="kClientWidth">クライアント領域の幅（px）</param>
    /// <param name="kClientHeight">クライアント領域の高さ（px）</param>
    /// <param name="viewWidth">正射影の表示横幅（ワールド単位）</param>
    /// <param name="viewHeight">正射影の表示縦幅（ワールド単位）</param>
    void InitializeOrthographic(int kClientWidth, int kClientHeight, float viewWidth, float viewHeight);

    // 追従対象座標ポインタ（非所有、nullptr時は追従しない）
    void SetFollowTarget(const Vector3* target) { followTarget_ = target; }

    bool IsFollowEnabled() const { return isFollowEnabled_; }
    void SetFollowEnabled(bool enable) { isFollowEnabled_ = enable; }

    const Vector3& GetFollowOffset() const { return followOffset_; }
    void SetFollowOffset(const Vector3& offset) { followOffset_ = offset; }

    bool IsOrthographic() const { return isOrthographic_; }
    void SetOrthographic(bool isOrtho) { isOrthographic_ = isOrtho; }

    void SetOrthoViewSize(float width, float height) { orthoWidth_ = width; orthoHeight_ = height; }
    float GetOrthoWidth() const { return orthoWidth_; }
    float GetOrthoHeight() const { return orthoHeight_; }

    bool IsTransitioning() const { return isTransitioning_; }
    
    int GetCurrentRoomX() const { return currentRoomX_; }
    int GetCurrentRoomY() const { return currentRoomY_; }

    /// <summary>
    /// ルーム境界データ（フリップスクロールおよびクランプ範囲用）を設定する
    /// </summary>
    void SetRooms(const std::vector<StageRoom>& rooms) {
        rooms_ = rooms;
    }

    /// <summary>
    /// 追従ターゲットと所属ルームに基づいてカメラ位置を補間なしで即座に合わせる
    /// </summary>
    void SnapToTarget();

    float GetFollowLerp() const { return followLerp_; }
    void SetFollowLerp(float lerp) { followLerp_ = lerp; }

    float GetTransitionLerp() const { return transitionLerp_; }
    void SetTransitionLerp(float lerp) { transitionLerp_ = lerp; }

    float GetScale() const { return scale_; }

    /// <summary>
    /// 正射影時の拡大率を設定し、orthoHeight_・orthoWidth_ を連動更新する
    /// </summary>
    void SetScale(float scale) {
        scale_ = (scale > 0.01f) ? scale : 0.01f;
        orthoHeight_ = 11.25f / scale_;
        float aspect = (GetClientHeight() > 0) ? ((float)GetClientWidth() / (float)GetClientHeight()) : (16.0f / 9.0f);
        orthoWidth_ = orthoHeight_ * aspect;
    }

    const Vector3& GetBaseRotation() const { return baseRotation_; }
    void SetBaseRotation(const Vector3& rot) { baseRotation_ = rot; }

    /// <summary>
    /// JSON設定ファイルからカメラパラメータを読み込む
    /// </summary>
    void LoadConfig(const std::string& filepath = "resources/json/shared/camera_config.json");

    /// <summary>
    /// 現在のカメラパラメータをJSON設定ファイルへ保存する
    /// </summary>
    void SaveConfig(const std::string& filepath = "resources/json/shared/camera_config.json");

private:
    // 正射影モード時の追従計算・行列生成を行う
    void UpdateMatrixOrthographic();

    // 追従ターゲットのワールド座標へのポインタ（非所有、未設定時はnullptr）
    const Vector3* followTarget_ = nullptr;
    // ターゲット追従を有効にするか
    bool isFollowEnabled_ = true;
    // ターゲット座標に加算する追従オフセット（ワールド単位）
    Vector3 followOffset_ = { 0.0f, 0.0f, 0.0f };
    // 正射影（2D）モードか否か
    bool isOrthographic_ = false;

    // 正射影の表示横幅（ワールド単位）
    float orthoWidth_ = 20.0f;
    // 正射影の表示縦幅（ワールド単位）
    float orthoHeight_ = 11.25f;
    // 正射影のズーム拡大率（1.0が基準）
    float scale_ = 1.0f;

    // ステージ内のルーム境界矩形リスト
    std::vector<StageRoom> rooms_;

    // 通常追従時の線形補間係数（0.0〜1.0）
    float followLerp_ = 0.1f;
    // ルーム切り替え時の線形補間係数（0.0〜1.0）
    float transitionLerp_ = 0.15f;

    // 現在の所属ルームインデックス（X方向/ルーム番号）
    int currentRoomX_ = 0;
    // 現在の所属ルーム座標（Y方向、rooms_使用時は0）
    int currentRoomY_ = 0;
    // ルーム間の画面遷移補間中フラグ
    bool isTransitioning_ = false;

    // 画面揺れの最大振幅（ワールド単位）
    float shakeStrength_ = 0.0f;
    // 画面揺れの総持続時間（秒）
    float shakeDuration_ = 0.0f;
    // 画面揺れの残り時間（秒）
    float shakeTimer_ = 0.0f;
    // 今フレームの画面揺れオフセット（ワールド単位）
    Vector3 shakeOffset_ = {0.0f, 0.0f, 0.0f};

    // JSON等から読み込んだ基準オイラー回転角（ラジアン）
    Vector3 baseRotation_ = {0.0f, 0.0f, 0.0f};
};