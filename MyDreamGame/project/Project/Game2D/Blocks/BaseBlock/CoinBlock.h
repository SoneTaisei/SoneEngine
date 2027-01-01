#pragma once
#include "Game2D/Blocks/BaseBlock.h"

/// <summary>
/// プレイヤーが取得できる収集用コインアイテムブロック
/// </summary>
class CoinBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// Transform・コライダー・初期位置を初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    /// <summary>
    /// 回転および取得時の上昇・フェードアウト演出を更新する
    /// </summary>
    void Update() override;

    /// <summary>
    /// プレイヤー接触時にスコアを加算し取得済み状態にする
    /// </summary>
    void OnCollision(Player2D* player) override;

    /// <summary>
    /// 保存済みでなければ未取得状態・初期位置へ戻す
    /// </summary>
    void Reset() override;

    bool IsCollected() const { return isCollected_; }
    bool IsSaved() const { return isSaved_; }

    /// <summary>
    /// 取得済みであればチェックポイント等に状態を確定保存する
    /// </summary>
    void SaveCollected();

    /// <summary>
    /// 保存済みの取得状態を即時反映し非表示・当たり判定無効にする
    /// </summary>
    void ApplySavedState();

    /// <summary>
    /// 保存済み状態をクリアして未取得状態へリセットする
    /// </summary>
    void ClearSavedState();

    const Vector3& GetInitialPosition() const { return initialPosition_; }
private:
    // Y軸回転角（ラジアン）
    float rotationY_ = 0.0f;
    // 現在の取得済みフラグ
    bool isCollected_ = false;
    // チェックポイント等で取得状態が確定保存されているか
    bool isSaved_ = false;
    // 取得演出の経過時間（秒）
    float collectTimer_ = 0.0f;
    // 取得演出の総時間（秒）
    float collectDuration_ = 0.3f;
    // 現在のワールド座標
    Vector3 position_ = {0.0f, 0.0f, 0.0f};
    // リセット復帰用の初期ワールド座標
    Vector3 initialPosition_ = {0.0f, 0.0f, 0.0f};
};
