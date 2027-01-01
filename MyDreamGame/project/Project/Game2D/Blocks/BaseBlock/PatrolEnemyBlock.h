#pragma once
#include "Game2D/Blocks/BaseBlock.h"

/// <summary>
/// 壁や崖端で折り返しながら巡回移動する球体エネミーブロック
/// </summary>
class PatrolEnemyBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// 球体モデル・テクスチャ・初期座標・コライダーを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;
    
    /// <summary>
    /// 壁・崖検知、重力落下、巡回移動、転がり回転を更新する
    /// </summary>
    void Update() override;
    
    bool IsSolid() const override { return false; }
    bool IsHazard() const override { return true; }

    /// <summary>
    /// プレイヤー接触時に死亡処理を呼ぶ
    /// </summary>
    void OnCollision(Player2D* player) override;

    /// <summary>
    /// JSONプロパティから移動速度を読み込む
    /// </summary>
    void SetProperties(const nlohmann::json& properties) override;

    /// <summary>
    /// 位置・速度・向きを初期状態へリセットする
    /// </summary>
    void Reset() override;

private:
    // 現在のワールド座標
    Vector3 currentPos_ = {0.0f, 0.0f, 0.0f};
    // リセット復帰用の初期ワールド座標
    Vector3 startPos_ = {0.0f, 0.0f, 0.0f};
    // 現在のワールド速度（ワールド単位/秒）
    Vector3 velocity_ = {0.0f, 0.0f, 0.0f};
    // 横移動速度の大きさ（ワールド単位/秒）
    float moveSpeed_ = 2.5f;
    // 現在の移動方向（1.0f: 右, -1.0f: 左）
    float moveDir_ = 1.0f;
    // 重力加速度（ワールド単位/秒^2）
    float gravity_ = -20.0f;
    // 転がり表現用のZ軸回転角（ラジアン）
    float rollAngle_ = 0.0f;
    // 球体の当たり判定半径（ワールド単位）
    float radius_ = 0.5f;
    // 接地状態フラグ
    bool isOnGround_ = false;
};
