#pragma once
#ifdef USE_IMGUI
#include "Scene/IScene.h"
#include <memory>
#include <vector>
#include "GameObject/GameObject.h"
#include "GameObject/PrimitiveObject.h"
#include "Graphics/Skybox.h"

class GPUParticleSystem;

/// <summary>
/// GPUパーティクルエディタ専用の3Dプレビューシーンクラス
/// </summary>
class GPUParticlePreviewScene : public IScene {
public:
    GPUParticlePreviewScene() = default;
    ~GPUParticlePreviewScene() override = default;

    /// <summary>
    /// プレビュー用のスカイボックスなどのシーンリソースを初期化する
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// シーン開始時に呼ばれ、シーンマネージャへの参照を保持する
    /// </summary>
    /// <param name="sceneManager">呼び出し元シーンマネージャ（非所有）</param>
    void OnEnter(SceneManager* sceneManager) override;

    /// <summary>
    /// シーン終了時の後処理を行う
    /// </summary>
    /// <param name="sceneManager">呼び出し元シーンマネージャ（非所有）</param>
    void OnExit(SceneManager* sceneManager) override;

    /// <summary>
    /// 通常再生中のシーン更新を行う
    /// </summary>
    /// <param name="sceneManager">呼び出し元シーンマネージャ（非所有）</param>
    void Update(SceneManager* sceneManager) override;

    /// <summary>
    /// エディタモード中のプレビューシーン更新を行う
    /// </summary>
    void UpdateEditor() override;

    /// <summary>
    /// スカイボックスとプレビュー対象のGPUパーティクルシステムを描画する
    /// </summary>
    /// <param name="viewProjectionMatrix">カメラのビュー射影行列</param>
    void Draw(const Matrix4x4& viewProjectionMatrix) override;

    /// <summary>
    /// シーン固有のImGuiデバッグ表示を行う
    /// </summary>
    /// <param name="selectedPrimitive">選択中のプリミティブ（非所有、nullptr可）</param>
    void DisplayImGui(PrimitiveObject* selectedPrimitive = nullptr) override;

    std::vector<Object3D*> GetObjects() override { return {}; }
    std::vector<std::shared_ptr<GameObject>> GetGameObjects() override { return gameObjects_; }
    std::vector<PrimitiveObject*> GetPrimitives() override;

    void SetParticleSystem(GPUParticleSystem* system) { particleSystem_ = system; }

private:
    // シーンに配置されるゲームオブジェクト一覧
    std::vector<std::shared_ptr<GameObject>> gameObjects_;
    // 床グリッド表示用のプリミティブ（現在未生成時はnullptr）
    std::unique_ptr<PrimitiveObject> gridFloorObj_;
    // 背景用スカイボックス
    std::unique_ptr<Skybox> skybox_;
    // スカイボックス用キューブマップのテクスチャハンドル
    uint32_t skyboxTextureHandle_ = 0;
    // プレビュー描画するGPUパーティクルシステム（非所有、未設定時はnullptr）
    GPUParticleSystem* particleSystem_ = nullptr;
    // 描画時のParticleCommon取得に使うシーンマネージャ（非所有、未設定時はnullptr）
    SceneManager* sceneManager_ = nullptr;
};
#endif // USE_IMGUI
