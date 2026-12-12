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

class BaseMapObject {
public:
    BaseMapObject(MapChip2D* map, int chipX, int chipY) 
        : map_(map), chipX_(chipX), chipY_(chipY) {}
    virtual ~BaseMapObject() = default;

    virtual void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) {}
    
    virtual void Update() {
        if (gameObject_) {
            gameObject_->Update();
        }
    }
    
    virtual void Draw() {
        if (gameObject_) {
            gameObject_->Draw(); // Rendererへの登録が行われる
        }
    }

    // 当たり判定の性質
    virtual bool IsSolid() const { return false; }
    virtual bool IsOneWay() const { return false; }
    virtual bool IsHazard() const { return false; }
    

    // プレイヤーと接触した際の処理
    virtual void OnCollision(Player2D* player) {}
    
    virtual void OnPlayerStand() {}
    
    // プレイヤーが横などから接触した際の処理
    virtual void OnPlayerTouch() {}

    // Jsonプロパティの受け取り
    virtual void SetProperties(const nlohmann::json& properties) {}
    virtual void GetProperties(nlohmann::json& properties) const {}

    // JSON/エディタ定義のベースカラー・スケールをブロックへ反映
    virtual void SetBaseColor(const Vector4& color) {}
    virtual void SetBaseScale(const Vector3& scale) {}

    // リセット処理（プレイヤー死亡時・リトライ時等）
    virtual void Reset() {}

#ifdef USE_IMGUI
    // ImGuiによるブロックパラメータの調整やデバッグ操作用UI
    virtual void DrawImGui() {}
#endif

    // 配置チップ座標（エディタの一覧表示等に使う）
    int GetChipX() const { return chipX_; }
    int GetChipY() const { return chipY_; }

    GameObject* GetGameObject() const { return gameObject_.get(); }
    void SetGameObject(std::unique_ptr<GameObject> obj) { gameObject_ = std::move(obj); }
    
    // 消滅フラグ（コイン取得時など）
    bool IsDestroyed() const { return isDestroyed_; }
    void Destroy() { isDestroyed_ = true; }
    void SetDestroyed(bool destroyed) { isDestroyed_ = destroyed; }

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
    MapChip2D* map_ = nullptr;
    int chipX_ = 0;
    int chipY_ = 0;
    std::unique_ptr<GameObject> gameObject_;
    bool isDestroyed_ = false;
};
