#pragma once
#include "Scene/IScene.h"
#include "Resource/Sprite/Sprite.h"
#include "Core/Utility/Utilityfunctions.h"
#include <memory>
#include "Graphics/Skybox.h"
#include "GameObject/PrimitiveObject.h"
#include "Game2D/UI/TitleDirector.h"
#include <vector>

/// <summary>
/// タイトルロゴとスタート案内の2DスプライトおよびSkyboxを表示するタイトルシーン
/// </summary>
class TitleScene : public IScene {
public:
    ~TitleScene() override;

    /// <summary>
    /// カメラ・Skybox・タイトルおよびスタート用UIスプライトを初期化する
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// シーン開始時にカメラ位置と回転を初期位置へリセットする
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void OnEnter(SceneManager *sceneManager) override;

    /// <summary>
    /// シーン終了時の後処理を行う
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void OnExit(SceneManager *sceneManager) override;

    /// <summary>
    /// 開始入力の監視とタイトル浮遊／点滅アニメーションを更新する
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void Update(SceneManager *sceneManager) override;

    /// <summary>
    /// 背景Skyboxの描画とモデル用PSOの復帰を行う
    /// </summary>
    void Draw(const Matrix4x4 &viewProjectionMatrix) override;

    /// <summary>
    /// タイトルおよびスタート表示の2Dスプライトを最前面へ描画する
    /// </summary>
    void Draw2D() override;

    /// <summary>
    /// デバッグ調整用のImGuiを表示する
    /// </summary>
    /// <param name="selectedPrimitive">ヒエラルキーで選択中のプリミティブ（非所有、nullptr許容）</param>
    void DisplayImGui(PrimitiveObject* selectedPrimitive = nullptr) override;

    // --- ヒエラルキー取得 ---
    std::vector<Object3D *> GetObjects() override;
    std::vector<ParticleManager *> GetParticles() override;
    std::vector<PrimitiveObject *> GetPrimitives() override;

private:
    // --- UIスプライト ---
    // スタート表示画像のテクスチャハンドル
    uint32_t startTextureHandle_ = 0;
    // スタート案内表示用スプライト
    std::unique_ptr<Sprite> startSprite_;

    // タイトル画面の3D演出（ガイコツ・3Dロゴ・リフト・ばね）統括クラス
    std::unique_ptr<TitleDirector> titleDirector_;

    // --- タイトルシーン専用カメラ設定 ---
    // カメラのワールド座標と回転角（ラジアン）
    EulerTransform cameraTransform_{};
    // 描画に使用するビュープロジェクション行列
    Matrix4x4 viewProjection_{};

    // 背景空描画用のSkyboxインスタンス
    std::unique_ptr<Skybox> skybox_;
    // Skyboxキューブマップのテクスチャハンドル
    uint32_t skyboxTextureHandle_ = 0;

    // --- エディター停止中用 ---
    // エディタ停止中にスプライト配置やSkyboxを同期更新する
    void UpdateEditor() override;

    // シーン遷移直後の同一フレーム入力を無視するための初回フレーム判定フラグ
    bool isFirstFrame_ = true;
    // タイトル浮遊およびスタート明滅演出用の累積経過時間（秒）
    float animationTime_ = 0.0f;
};
