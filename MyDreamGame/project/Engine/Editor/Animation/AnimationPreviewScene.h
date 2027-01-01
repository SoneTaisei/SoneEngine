#pragma once
#ifdef USE_IMGUI
#include "Scene/IScene.h"
#include <d3d12.h>
#include <memory>
#include <vector>
#include "GameObject/GameObject.h"
#include "GameObject/PrimitiveObject.h"
#include "Component/MeshRendererComponent.h"
#include "Component/AnimatorComponent.h"
#include "Graphics/Skybox.h"
#include "AnimationLightingConfig.h"

/// <summary>
/// アニメーションエディター専用の3Dプレビューシーン
/// </summary>
class AnimationPreviewScene : public IScene {
public:
    AnimationPreviewScene() = default;
    ~AnimationPreviewScene() override = default;

    /// <summary>
    /// スカイボックス・床グリッド・対象モデル・専用ライティング用バッファを初期化する
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// プレビューシーン入場時にオブジェクトの初期更新を行う
    /// </summary>
    void OnEnter(SceneManager *sceneManager) override;

    /// <summary>
    /// プレビューシーン離脱時にヒエラルキー状態をJSONへ自動保存する
    /// </summary>
    void OnExit(SceneManager *sceneManager) override;

    /// <summary>
    /// プレビューシーンの毎フレーム更新処理を行う
    /// </summary>
    void Update(SceneManager *sceneManager) override;

    /// <summary>
    /// エディター停止・編集中のシーン更新処理を行う
    /// </summary>
    void UpdateEditor() override;

    /// <summary>
    /// 専用ライティングを適用してプレビューシーン内のオブジェクトを描画する
    /// </summary>
    void Draw(const Matrix4x4 &viewProjectionMatrix) override;

    /// <summary>
    /// シーン固有のImGui調整UIを描画する
    /// </summary>
    void DisplayImGui(PrimitiveObject* selectedPrimitive = nullptr) override;

    // --- ヒエラルキー用 ---

    /// <summary>
    /// シーン内のObject3D一覧を取得する（本シーンでは空配列を返す）
    /// </summary>
    std::vector<Object3D *> GetObjects() override;
    std::vector<std::shared_ptr<GameObject>> GetGameObjects() override { return gameObjects_; }

    /// <summary>
    /// シーン内のPrimitiveObject一覧（非所有ポインタ配列）を取得する
    /// </summary>
    std::vector<PrimitiveObject *> GetPrimitives() override;

    // --- モデル追加・削除 ---

    /// <summary>
    /// 指定モデルファイルを読み込み、GameObjectを生成してシーンへ追加する
    /// </summary>
    std::shared_ptr<GameObject> AddGameObjectFromModel(const std::string& directoryPath, const std::string& fileName, const std::string& displayName);

    /// <summary>
    /// 指定GameObjectをプレビューシーンから削除する
    /// </summary>
    /// <returns>削除に成功した場合はtrue</returns>
    bool RemoveGameObject(const std::shared_ptr<GameObject>& obj);

    // --- 選択中オブジェクト（表示対象のフィルタリング用） ---
    void SetSelectedGameObject(const std::shared_ptr<GameObject>& obj) { selectedGameObject_ = obj; }
    std::shared_ptr<GameObject> GetSelectedGameObject() const { return selectedGameObject_; }

    // --- アニメーションエディター専用ライティング ---
    AnimationLightingConfig& GetLightingConfig() { return lightingConfig_; }
    const AnimationLightingConfig& GetLightingConfig() const { return lightingConfig_; }
    void SetLightingConfig(const AnimationLightingConfig& cfg) { lightingConfig_ = cfg; }
    void ResetLightingConfig() { lightingConfig_.ResetToDefault(); }
    void SaveLightingConfig() { lightingConfig_.SaveToFile(); }
    void LoadLightingConfig() { lightingConfig_.LoadFromFile(); }

    // --- ヒエラルキーオブジェクトのJSON保存・読み込み・初期化 ---

    /// <summary>
    /// 配置中のオブジェクト構成をJSONファイルへ保存する
    /// </summary>
    /// <param name="filePath">保存先パス（空文字列時は既定パスを使用）</param>
    /// <returns>保存に成功した場合はtrue</returns>
    bool SaveHierarchyToJson(const std::string& filePath = "");

    /// <summary>
    /// JSONファイルから配置オブジェクト構成を読み込み復元する
    /// </summary>
    /// <param name="filePath">読み込み元パス（空文字列時は既定パスを使用）</param>
    /// <returns>読み込みに成功した場合はtrue</returns>
    bool LoadHierarchyFromJson(const std::string& filePath = "");

    /// <summary>
    /// ヒエラルキー構成を初期状態（デフォルトプレイヤーのみ）へリセットする
    /// </summary>
    void ResetHierarchyToDefault();

    /// <summary>
    /// ヒエラルキー保存用の既定JSONファイルパスを取得する
    /// </summary>
    static const char* GetDefaultHierarchyJsonPath();

private:
    /// <summary>
    /// スタジオライティング設定を専用定数バッファへ書き込みModelCommonへ適用する
    /// </summary>
    void ApplyAnimationLighting();

    /// <summary>
    /// デフォルトのプレイヤープレビュー用GameObjectを生成する
    /// </summary>
    std::shared_ptr<GameObject> CreateDefaultPlayerObject();

    // シーンに配置されている編集・プレビュー対象GameObjectリスト
    std::vector<std::shared_ptr<GameObject>> gameObjects_;
    // 初期プレイヤー用のGameObject参照
    std::shared_ptr<GameObject> playerObject_;
    // 現在選択中のGameObject（未選択時はnullptr）
    std::shared_ptr<GameObject> selectedGameObject_;
    // 背景の基準となる床グリッド用プリミティブオブジェクト
    std::unique_ptr<PrimitiveObject> gridFloorObj_;
    // 背景用スカイボックス
    std::unique_ptr<Skybox> skybox_;
    // スカイボックス用キューブマップテクスチャのハンドル
    uint32_t skyboxTextureHandle_ = 0;

    // アニメーションエディター専用のスタジオライティング設定
    AnimationLightingConfig lightingConfig_;

    // --- アニメーションエディター専用の独立定数バッファ (GPU非同期競合回避用) ---

    // 平行光源用の定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> animDirLightResource_;
    // 平行光源定数バッファへのマップ済みポインタ（リソース所有、非所有）
    DirectionalLight* mappedAnimDirLight_ = nullptr;
    // 点光源用の定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> animPointLightResource_;
    // 点光源定数バッファへのマップ済みポインタ（リソース所有、非所有）
    PointLight* mappedAnimPointLight_ = nullptr;
    // スポットライト群用の定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> animSpotLightResource_;
    // スポットライト群定数バッファへのマップ済みポインタ（リソース所有、非所有）
    SpotLightGroup* mappedAnimSpotLight_ = nullptr;
};
#endif // USE_IMGUI
