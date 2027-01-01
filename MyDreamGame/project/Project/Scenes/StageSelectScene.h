#pragma once
#include "Scene/IScene.h"
#include <memory>
#include "GameObject/GameObject.h"
#include "Component/PrimitiveRendererComponent.h"
#include "Graphics/Skybox.h"

#include <string>
#include <vector>

/// <summary>
/// 3Dステージボックスの回転・スライド選択でプレイするステージを選ぶシーン
/// </summary>
class StageSelectScene : public IScene {
public:
    ~StageSelectScene() override;

    /// <summary>
    /// ステージボックス・Skybox・設定ファイルの読み込みと初期化を行う
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// シーン開始時にカメラ位置を正面へリセットする
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void OnEnter(SceneManager *sceneManager) override;

    /// <summary>
    /// シーン終了時に選択されたステージパスを次シーンへ引き渡す
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void OnExit(SceneManager *sceneManager) override;

    /// <summary>
    /// カメラ同期・ステージ選択入力・ステージボックスの補間アニメーションを更新する
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void Update(SceneManager *sceneManager) override;

    /// <summary>
    /// Skyboxおよび各ステージ選択ボックスを描画する
    /// </summary>
    void Draw(const Matrix4x4 &viewProjectionMatrix) override;

    /// <summary>
    /// 現在の選択操作案内とステージ設定エディタ用のImGuiを描画する
    /// </summary>
    /// <param name="selectedPrimitive">ヒエラルキーで選択中のプリミティブ（非所有、nullptr許容）</param>
    void DisplayImGui(PrimitiveObject* selectedPrimitive = nullptr) override;

    // --- ヒエラルキー取得 ---
    std::vector<Object3D *> GetObjects() override;
    std::vector<std::shared_ptr<GameObject>> GetGameObjects() override { return gameObjects_; }

private:
    // ステージ設定（stage_config.txt）をファイルへ保存する
    void SaveConfig();
    // ステージ設定（stage_config.txt）をファイルから読み込む
    void LoadConfig();

    /// <summary>
    /// 各ステージに割り当てるマップファイルパスの設定データ
    /// </summary>
    struct StageConfig {
        // 割り当てられたマップファイル名またはパス
        char jsonPath[256];
    };

    // 現在選択中のステージインデックス（0〜kMaxSelectableStages-1）
    int currentStageIndex_ = 0;
    // エディタ設定上で扱う選択可能ステージ数
    int stageCount_ = 1;
    // ステージごとのマップファイル割り当て設定配列
    std::vector<StageConfig> stageConfigs_;

    // シーンが管理するステージボックスGameObject一覧
    std::vector<std::shared_ptr<GameObject>> gameObjects_;

    // カメラのワールド座標と回転角（ラジアン）
    EulerTransform cameraTransform_;
    // カメラ描画に使用するビュープロジェクション行列
    Matrix4x4 viewProjection_;

    // 背景空描画用のSkyboxインスタンス
    std::unique_ptr<Skybox> skybox_;
    // Skyboxキューブマップのテクスチャハンドル
    uint32_t skyboxTextureHandle_ = 0;

    // シーン遷移直後の誤操作を防ぐための入力受付遅延タイマー（秒）
    float inputDelayTimer_ = 0.5f;

    // 選択可能なステージの最大数
    static constexpr int kMaxSelectableStages = 3;

    /// <summary>
    /// ステージ選択用の3Dボックス1つ分のアニメーション状態
    /// </summary>
    struct StageBoxData {
        // 描画・トランスフォーム保持用のGameObject
        std::shared_ptr<GameObject> gameObject;
        // 現在のワールド座標
        Vector3 position{0.0f, 0.0f, 0.0f};
        // 現在のオイラー角（ラジアン）
        Vector3 rotation{0.0f, 0.0f, 0.0f};
        // 現在の均等スケール倍率
        float scale = 1.0f;
    };
    // 各ステージに対応するボックスデータ配列
    std::vector<StageBoxData> stageBoxes_;

    // 隣接するステージボックス同士のX方向間隔（ワールド単位）
    float boxSpacing_ = 3.2f;
    // 選択中ステージボックスの目標スケール倍率
    float selectedScale_ = 1.8f;
    // 非選択ステージボックスの目標スケール倍率
    float unselectedScale_ = 1.2f;
    // 選択中ステージボックスの目標ワールドZ座標
    float selectedZ_ = 0.0f;
    // 非選択ステージボックスの目標ワールドZ座標
    float unselectedZ_ = 1.5f;
    // 選択中ステージボックスのY軸回転速度（ラジアン/秒）
    float rotateSpeed_ = 1.2f;
    // ステージボックス描画にライティングを有効化するか
    bool enableLighting_ = false;

    // エディタ上で選択可能なMapDataディレクトリ内のマップファイル名一覧
    std::vector<std::string> availableMapFiles_;
    // MapDataディレクトリを走査して選択可能マップファイル一覧を更新する
    void RefreshAvailableMapFiles();

    // 指定ステージインデックスに対応するマップファイルのフルパスを解決する
    std::string ResolveStageMapPath(int stageIndex) const;
};
