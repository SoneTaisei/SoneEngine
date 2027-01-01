#pragma once
#include "Scene/IScene.h"
#include "Scene/LevelDataLoader.h"
#include "GameObject/Object3D.h"
#include "Graphics/Camera.h"
#include "Graphics/Camera/DebugCamera.h"
#include <memory>
#include <vector>

/// <summary>
/// Blenderから出力したレベルデータ（JSON）を読み込み、3D空間で確認・テストするシーン
/// </summary>
class BlenderLevelTestScene : public IScene {
public:
    BlenderLevelTestScene() = default;
    ~BlenderLevelTestScene() override = default;

    /// <summary>
    /// 3Dカメラ・レベルローダー・自キャラ・敵キャラを初期化する
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// シーン開始時にカメラ情報をCameraManagerへ登録する
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void OnEnter(SceneManager* sceneManager) override;

    /// <summary>
    /// シーン終了時の後処理を行う
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void OnExit(SceneManager* sceneManager) override;

    /// <summary>
    /// カメラ・自キャラ操作・配置オブジェクトの更新と戻る入力の判定を行う
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void Update(SceneManager* sceneManager) override;

    /// <summary>
    /// エディタ停止中（Pause中）のカメラと3Dオブジェクト同期を行う
    /// </summary>
    void UpdateEditor() override;

    /// <summary>
    /// 自キャラ・敵キャラ・レベルオブジェクトを描画する
    /// </summary>
    void Draw(const Matrix4x4& viewProjectionMatrix) override;

    /// <summary>
    /// カメラ・スポーンオブジェクト情報およびレベルローダーのImGuiを描画する
    /// </summary>
    /// <param name="selectedPrimitive">ヒエラルキーで選択中のプリミティブ（非所有、nullptr許容）</param>
    void DisplayImGui(PrimitiveObject* selectedPrimitive = nullptr) override;

    /// <summary>
    /// ヒエラルキー表示用の3Dオブジェクト一覧を取得する
    /// </summary>
    std::vector<Object3D*> GetObjects() override;

private:
    // 指定パスからレベルデータを再読み込みしてオブジェクト群を再生成する
    void ReloadLevel(const std::string& filePath);

private:
    // Blender出力レベルJSONの読み込みとオブジェクト生成担当
    std::unique_ptr<LevelDataLoader> levelDataLoader_;
    // レベルデータから生成された配置3Dオブジェクト群
    std::vector<std::unique_ptr<Object3D>> levelObjects_;
    // テスト操作用の自キャラ3Dオブジェクト
    std::unique_ptr<Object3D> player_;
    // レベル配置データから生成された敵キャラ3Dオブジェクト配列
    std::vector<std::unique_ptr<Object3D>> enemies_;

    // 3D空間確認用の通常透視投影カメラ
    std::unique_ptr<Camera> camera_;
    // 自由視点操作用のデバッグカメラ
    std::unique_ptr<DebugCamera> debugCamera_;

    // 通常カメラの代わりにデバッグカメラを使用するか
    bool useDebugCamera_ = true;
    // 現在読み込んでいるレベルJSONファイルのパス
    std::string currentLevelPath_ = "../tools/TL.json";
};
