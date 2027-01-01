#pragma once
#include <vector>
#include "Core/Utility/Structs.h"

class ColliderComponent;

/// <summary>
/// シーン内のコライダーの登録管理・空間クエリ・デバッグ描画を行うマネージャ
/// </summary>
class CollisionManager {
public:
    static CollisionManager* GetInstance();

    /// <summary>
    /// コライダーを管理対象に登録する（nullptrは無視、重複登録はしない）
    /// </summary>
    /// <param name="collider">登録するコライダー（非所有）</param>
    void RegisterCollider(ColliderComponent* collider);

    /// <summary>
    /// コライダーを管理対象から解除する（nullptrは無視）
    /// </summary>
    /// <param name="collider">解除するコライダー</param>
    void UnregisterCollider(ColliderComponent* collider);

    // --- 空間クエリ・更新 ---

    /// <summary>
    /// 指定した2D AABBと交差するコライダーの一覧を取得する
    /// </summary>
    /// <param name="aabb">判定対象の2D AABB（ワールド座標）</param>
    /// <param name="layerMask">抽出するレイヤーのビットマスク</param>
    /// <returns>交差したコライダーへの非所有ポインタ一覧</returns>
    std::vector<ColliderComponent*> GetCollidersInAABB(const AABB2D& aabb, uint32_t layerMask = 0xFFFFFFFF) const;

    /// <summary>
    /// 毎フレームの当たり判定更新処理（現在はクエリ方式のため空実装）
    /// </summary>
    void Update();

    /// <summary>
    /// 登録されている全コライダーを解除する（シーン切り替え時用）
    /// </summary>
    void Clear();

    // --- デバッグ描画設定 ---
    bool IsDebugDrawEnabled() const { return isDebugDrawEnabled_; }
    void SetDebugDrawEnabled(bool enabled) { isDebugDrawEnabled_ = enabled; }

    bool IsDepthTestEnabled() const { return isDepthTestEnabled_; }
    void SetDepthTestEnabled(bool enabled) { isDepthTestEnabled_ = enabled; }

    /// <summary>
    /// 登録中のコライダーを3Dワイヤーフレームとして描画する（深度テスト設定に準拠）
    /// </summary>
    /// <param name="commandList">描画先のコマンドリスト（nullptr時は何もしない）</param>
    /// <param name="viewProjectionMatrix">ビュー・プロジェクション行列</param>
    void Draw3D(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjectionMatrix);

private:
    CollisionManager() = default;
    ~CollisionManager() = default;
    CollisionManager(const CollisionManager&) = delete;
    CollisionManager& operator=(const CollisionManager&) = delete;

    // 登録中のコライダー一覧（非所有、解除はコライダー破棄時またはClearで行う）
    std::vector<ColliderComponent*> colliders_;
    // デバッグ用ワイヤーフレーム描画を有効にするかのフラグ
    bool isDebugDrawEnabled_ = false;
    // デバッグ描画時に深度テストを有効にするかのフラグ
    bool isDepthTestEnabled_ = true;
};
