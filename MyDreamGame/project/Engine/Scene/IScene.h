#pragma once
#include <memory>
#include <string>
#include <wrl.h>
#include"Core/Utility/UtilityFunctions.h"
#include "GameObject/GameObject.h"

// 前方宣言
class SceneManager;
class SpriteCommon;
class ModelCommon;
class ParticleCommon;
class Object3D;
class ParticleManager;
class PrimitiveObject;
class GameCamera;
class MapChip2D;

/// <summary>
/// 各ゲームシーンが継承するシーン基底インターフェース
/// </summary>
class IScene {
public:
    virtual ~IScene() = default;

    /// <summary>
    /// シーンの初期化処理を行う（シーン生成時に一度だけ呼ばれる）
    /// </summary>
    virtual void Initialize() = 0;

    /// <summary>
    /// シーンがアクティブになった直後に呼ばれる
    /// </summary>
    /// <param name="sceneManager">呼び出し元のSceneManager（非所有）</param>
    virtual void OnEnter(SceneManager* sceneManager) {}

    /// <summary>
    /// 他のシーンへ遷移する直前に呼ばれる
    /// </summary>
    /// <param name="sceneManager">呼び出し元のSceneManager（非所有）</param>
    virtual void OnExit(SceneManager* sceneManager) {}

    /// <summary>
    /// シーンの毎フレーム更新処理を行う
    /// </summary>
    /// <param name="sceneManager">遷移要求などに使用するSceneManager（非所有）</param>
    virtual void Update(SceneManager *sceneManager) = 0;

    /// <summary>
    /// エディター停止中のトランスフォーム行列等の再計算を行う
    /// </summary>
    virtual void UpdateEditor() {}

    /// <summary>
    /// 3Dシーンの描画処理を行う
    /// </summary>
    /// <param name="viewProjectionMatrix">カメラのビュー射影行列</param>
    virtual void Draw(const Matrix4x4 &viewProjectionMatrix) = 0;

    /// <summary>
    /// 2DスプライトおよびUIの最前面描画を行う（3D描画の後に呼ばれる）
    /// </summary>
    virtual void Draw2D() {}

    /// <summary>
    /// エディター上のウィンドウ前面オーバーレイに2D描画を行う（ImGuiのWindowDrawListを使用）
    /// </summary>
    /// <param name="viewProjectionMatrix">カメラのビュー射影行列</param>
    virtual void DrawEditorOverlay(const Matrix4x4 &viewProjectionMatrix) {}

    /// <summary>
    /// シーン固有のImGuiデバッグ・インスペクター表示を行う
    /// </summary>
    /// <param name="selectedPrimitive">エディターで選択中のプリミティブ（未選択時はnullptr）</param>
    virtual void DisplayImGui(PrimitiveObject* selectedPrimitive = nullptr) {}

    /// <summary>
    /// ヒエラルキー表示用のObject3Dリストを取得する
    /// </summary>
    /// <returns>非所有ポインタの配列（デフォルトは空）</returns>
    virtual std::vector<Object3D *> GetObjects() { return {}; }

    /// <summary>
    /// ヒエラルキー表示用のGameObjectリストを取得する
    /// </summary>
    virtual std::vector<std::shared_ptr<GameObject>> GetGameObjects() { return {}; }

    /// <summary>
    /// ヒエラルキー表示用のParticleManagerリストを取得する
    /// </summary>
    /// <returns>非所有ポインタの配列（デフォルトは空）</returns>
    virtual std::vector<ParticleManager *> GetParticles() { return {}; }

    /// <summary>
    /// ヒエラルキー表示用のPrimitiveObjectリストを取得する
    /// </summary>
    /// <returns>非所有ポインタの配列（デフォルトは空）</returns>
    virtual std::vector<PrimitiveObject *> GetPrimitives() { return {}; }

    /// <summary>
    /// シーンが保持する2Dマップチップを取得する
    /// </summary>
    /// <returns>マップチップへの非所有ポインタ（未使用時はnullptr）</returns>
    virtual MapChip2D* GetMapChip() { return nullptr; }

    /// <summary>
    /// シーンが保持する2Dプレイヤーを取得する
    /// </summary>
    /// <returns>プレイヤーへの非所有ポインタ（未使用時はnullptr）</returns>
    virtual class Player2D* GetPlayer() { return nullptr; }

    /// <summary>
    /// シーンに対応する3Dモデル配置JSONのファイルパスを取得する
    /// </summary>
    virtual std::string GetLevelDataJsonPath() const {
        return "resources/json/shared/LevelData/placed_models.json";
    }

#include <format>

    virtual void SetModelCommon(ModelCommon* modelCommon) {
        OutputDebugStringA(std::format("[DEBUG] IScene::SetModelCommon - ptr: {}\n", (void*)modelCommon).c_str());
        modelCommon_ = modelCommon;
    }

    virtual void SetParticleCommon(ParticleCommon *particleCommon) {
        particleCommon_ = particleCommon;
    }

    virtual void SetGameCamera(GameCamera* gameCamera) {
        gameCamera_ = gameCamera;
    }

    void SetSpriteCommon(SpriteCommon *spriteCommon) {
        spriteCommon_ = spriteCommon;
    }
    ParticleCommon *GetParticleCommon() const { return particleCommon_; }
    ModelCommon *GetModelCommon() const { return modelCommon_; }
    SpriteCommon *GetSpriteCommon() const { return spriteCommon_; }
    GameCamera *GetGameCamera() const { return gameCamera_; }

private:
    // 2Dスプライト共通管理クラスへのポインタ（非所有、未設定時はnullptr）
    SpriteCommon *spriteCommon_ = nullptr;
    // 3Dモデル共通管理クラスへのポインタ（非所有、未設定時はnullptr）
    ModelCommon* modelCommon_ = nullptr;
    // パーティクル共通管理クラスへのポインタ（非所有、未設定時はnullptr）
    ParticleCommon *particleCommon_ = nullptr;
    // ゲームカメラへのポインタ（非所有、未設定時はnullptr）
    GameCamera *gameCamera_ = nullptr;
    
};