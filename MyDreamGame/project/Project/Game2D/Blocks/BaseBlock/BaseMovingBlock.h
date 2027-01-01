#pragma once
#include "../BaseBlock.h"

/// <summary>
/// 移動するブロック共通の基底クラス
/// </summary>
class BaseMovingBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;
    ~BaseMovingBlock() override = default;

    /// <summary>
    /// 現在のワールド移動速度ベクトルを取得する
    /// </summary>
    virtual Vector3 GetVelocity() const = 0;

    /// <summary>
    /// ブロックから離れた際にプレイヤーへ引き継ぐ慣性の持続時間（秒）を取得する
    /// </summary>
    virtual float GetInertiaTime() const { return 0.5f; }

protected:
    /// <summary>
    /// 移動ブロック用のコライダー（移動フラグ・初速付き）を初期化する
    /// </summary>
    void SetupMovingCollider();
};