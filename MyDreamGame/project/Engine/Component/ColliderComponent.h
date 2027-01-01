#pragma once
#include "Component/IComponent.h"
#include "Core/Utility/Structs.h"
#include <functional>

class LineRenderer;

/// <summary>
/// 当たり判定のフィルタリングに使用するコリジョンレイヤー（ビットフラグ）
/// </summary>
enum ColliderLayer : uint32_t {
    kLayerPlayer = 1 << 0,     // プレイヤー本体
    kLayerBlock = 1 << 1,      // 地形・ブロック
    kLayerItem = 1 << 2,       // アイテム
    kLayerTrigger = 1 << 3,    // トリガー領域
    kLayerPlayerHead = 1 << 4, // プレイヤー頭部判定
};

/// <summary>
/// コライダーの形状種別
/// </summary>
enum class ColliderType {
    kAABB,         // 軸平行境界ボックス
    kOBB,          // 有向境界ボックス
    kSphere,       // 球体
    kBox = kAABB   // 後方互換用エイリアス
};

/// <summary>
/// コライダーコンポーネント基底クラス（CollisionManagerへの自動登録と共通プロパティを管理）
/// </summary>
class ColliderComponent : public IComponent {
public:
    ColliderComponent();
    ~ColliderComponent() override;

    /// <summary>
    /// CollisionManagerへ自身を登録する
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// 毎フレームの更新処理
    /// </summary>
    void Update() override;
    void DisplayImGui() override = 0;

    /// <summary>
    /// 形状種別を取得する
    /// </summary>
    virtual ColliderType GetColliderType() const = 0;

    /// <summary>
    /// ワールド座標系での2D AABBを取得する
    /// </summary>
    virtual AABB2D GetAABB() const = 0;

    // --- 共通の物理プロパティ ---
    void SetLayerMask(uint32_t layer) { layerMask_ = layer; }
    uint32_t GetLayerMask() const { return layerMask_; }

    void SetIsSolid(bool solid) { isSolid_ = solid; }
    bool IsSolid() const { return isSolid_; }

    void SetIsOneWay(bool oneWay) { isOneWay_ = oneWay; }
    bool IsOneWay() const { return isOneWay_; }

    void SetIsMoving(bool moving) { isMoving_ = moving; }
    bool IsMoving() const { return isMoving_; }

    void SetVelocity(const Vector3 &vel) { velocity_ = vel; }
    Vector3 GetVelocity() const { return velocity_; }

    // --- カスタムAABB・ユーザーデータ ---

    /// <summary>
    /// 自動計算の代わりに使用する固定の2D AABBを設定する
    /// </summary>
    /// <param name="aabb">固定の2D AABB（ワールド座標）</param>
    void SetCustomAABB(const AABB2D &aabb) {
        customAABB_ = aabb;
        hasCustomAABB_ = true;
    }

    /// <summary>
    /// 固定のカスタムAABBを解除し、Transformベースの計算に戻す
    /// </summary>
    void ClearCustomAABB() { hasCustomAABB_ = false; }
    bool HasCustomAABB() const { return hasCustomAABB_; }
    const AABB2D &GetCustomAABB() const { return customAABB_; }

    void SetUserData(void *data) { userData_ = data; }
    void *GetUserData() const { return userData_; }

    /// <summary>
    /// デバッグ用の当たり判定ワイヤーフレームを描画する
    /// </summary>
    /// <param name="lineRenderer">描画に使用するLineRenderer（nullptr時は何もしない）</param>
    /// <param name="color">ワイヤーフレームの描画色（RGBA）</param>
    virtual void DrawDebug(LineRenderer *lineRenderer, const Vector4 &color) const = 0;

private:
    // 所属・判定対象を表すレイヤービットマスク
    uint32_t layerMask_ = 0xFFFFFFFF;
    // 物理的な押し戻し判定を行う実体コライダーかのフラグ
    bool isSolid_ = true;
    // 下からのすり抜けを許可する一方通行床かのフラグ
    bool isOneWay_ = false;
    // 移動床などの動的コライダーかのフラグ
    bool isMoving_ = false;
    // 移動コライダーの速度（ワールド単位/秒）
    Vector3 velocity_ = {0.0f, 0.0f, 0.0f};
    // 任意のユーザーデータへのポインタ（非所有、未設定時はnullptr）
    void *userData_ = nullptr;

    // 自動計算ではなく固定のカスタムAABBを使用するかのフラグ
    bool hasCustomAABB_ = false;
    // カスタム設定された2D AABB（ワールド座標）
    AABB2D customAABB_{};
};

#include "ColliderComponent/BoxColliderComponent.h"
#include "ColliderComponent/SphereColliderComponent.h"
