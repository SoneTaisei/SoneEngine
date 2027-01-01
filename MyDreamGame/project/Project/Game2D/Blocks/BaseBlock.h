#pragma once
#include <memory>
#include <nlohmann/json.hpp>
#include "Core/Utility/Structs.h"
#include "GameObject/GameObject.h"
#include "Component/TransformComponent.h"
#include "Component/PrimitiveRendererComponent.h"
#include "Component/MeshRendererComponent.h"
#include "Component/ColliderComponent.h"
class Player2D;
class MapChip2D;
struct ID3D12Device;
class Primitive;

/// <summary>
/// 2Dマップ上に配置されるブロックおよびギミックの共通基底クラス
/// </summary>
class BaseMapObject {
public:
    BaseMapObject(MapChip2D* map, int chipX, int chipY) 
        : map_(map), chipX_(chipX), chipY_(chipY) {}
    virtual ~BaseMapObject() = default;

    /// <summary>
    /// ブロックの見た目・Transform・コライダーを初期化する
    /// </summary>
    /// <param name="device">Direct3D 12 デバイス（非所有）</param>
    /// <param name="boxPrimitive">描画に使用する基本プリミティブ（非所有）</param>
    /// <param name="worldX">配置中心のワールドX座標</param>
    /// <param name="worldY">配置中心のワールドY座標</param>
    /// <param name="width">ワールド空間上の幅</param>
    /// <param name="height">ワールド空間上の高さ</param>
    virtual void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) {}
    
    /// <summary>
    /// 毎フレームの更新処理
    /// </summary>
    virtual void Update() {
        if (gameObject_) {
            gameObject_->Update();
        }
    }
    
    /// <summary>
    /// 描画登録処理
    /// </summary>
    virtual void Draw() {
        if (gameObject_) {
            gameObject_->Draw(); // Rendererへの登録が行われる
        }
    }

    // --- 当たり判定の性質 ---
    /// <summary>
    /// 通過できないソリッドな足場・壁として扱うか
    /// </summary>
    virtual bool IsSolid() const { return false; }

    /// <summary>
    /// 下から上へすり抜けられる一方通行ブロックか
    /// </summary>
    virtual bool IsOneWay() const { return false; }

    /// <summary>
    /// 接触時にプレイヤーを死亡させる危険物か
    /// </summary>
    virtual bool IsHazard() const { return false; }
    

    /// <summary>
    /// プレイヤーと接触した瞬間に呼ばれる処理
    /// </summary>
    /// <param name="player">接触したプレイヤー（非所有、nullptrの可能性あり）</param>
    virtual void OnCollision(Player2D* player) {}
    
    /// <summary>
    /// プレイヤーが上面に乗っている間の処理
    /// </summary>
    virtual void OnPlayerStand() {}
    
    /// <summary>
    /// プレイヤーが横または下から接触した際の処理
    /// </summary>
    virtual void OnPlayerTouch() {}

    /// <summary>
    /// JSONプロパティからパラメータを読み込む
    /// </summary>
    virtual void SetProperties(const nlohmann::json& properties) {}

    /// <summary>
    /// 現在のパラメータをJSONプロパティへ書き出す
    /// </summary>
    virtual void GetProperties(nlohmann::json& properties) const {}

    /// <summary>
    /// JSONやエディタ定義のベースカラーをブロックへ反映する
    /// </summary>
    virtual void SetBaseColor(const Vector4& color) {}

    /// <summary>
    /// JSONやエディタ定義のベーススケールをブロックへ反映する
    /// </summary>
    virtual void SetBaseScale(const Vector3& scale) {}

    /// <summary>
    /// 死亡時・リトライ時などにブロックの状態を初期化する
    /// </summary>
    virtual void Reset() {}

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiによるパラメータ調整・デバッグ用UIを描画する
    /// </summary>
    virtual void DrawImGui() {}
#endif // USE_IMGUI

    // 配置チップ座標（エディタの一覧表示等に使う）
    int GetChipX() const { return chipX_; }
    int GetChipY() const { return chipY_; }

    GameObject* GetGameObject() const { return gameObject_.get(); }
    void SetGameObject(std::unique_ptr<GameObject> obj) { gameObject_ = std::move(obj); }
    
    // 消滅フラグ（コイン取得時など）
    bool IsDestroyed() const { return isDestroyed_; }
    void Destroy() { isDestroyed_ = true; }
    void SetDestroyed(bool destroyed) { isDestroyed_ = destroyed; }

    /// <summary>
    /// GameObjectにマップブロック用のBoxColliderComponentを追加・初期化する
    /// </summary>
    void SetupCollider() {
        if (!gameObject_)
            return;
        auto *cc = gameObject_->AddComponent<BoxColliderComponent>();
        cc->SetLayerMask(kLayerBlock);
        cc->SetIsSolid(IsSolid());
        cc->SetIsOneWay(IsOneWay());
        cc->SetIsMoving(false);
        cc->SetVelocity({0.0f,0.0f,0.0f});
        cc->SetUserData(this);
        if (auto* tc = gameObject_->GetComponent<TransformComponent>()) {
            cc->SetBoxSize({1.0f, 1.0f, 1.0f}); // TransformComponentのスケールが反映されるので1.0でOK
        }
    }

    /// <summary>
    /// 当たり判定用のワールド座標AABBを取得する
    /// </summary>
    virtual AABB2D GetAABB() const {
        if (gameObject_) {
            if (auto* cc = gameObject_->GetComponent<ColliderComponent>()) {
                return cc->GetAABB();
            }
            if (auto* tc = gameObject_->GetComponent<TransformComponent>()) {
                const Vector3& pos = tc->GetPosition();
                const Vector3& scale = tc->GetScale();
                return {
                    pos.x - scale.x * 0.5f,
                    pos.y + scale.y * 0.5f,
                    pos.x + scale.x * 0.5f,
                    pos.y - scale.y * 0.5f
                };
            }
        }
        return { 0.0f, 0.0f, 0.0f, 0.0f };
    }

     MapChip2D *GetMap() const { return map_; }

private:
    // 所属するマップデータへの参照（非所有、未設定時はnullptr）
    MapChip2D* map_ = nullptr;
    // マップチップ上の配置Xインデックス
    int chipX_ = 0;
    // マップチップ上の配置Yインデックス
    int chipY_ = 0;
    // 描画・Transform・コライダーを保持するGameObject
    std::unique_ptr<GameObject> gameObject_;
    // ブロックが消滅済みかどうかのフラグ
    bool isDestroyed_ = false;
};
