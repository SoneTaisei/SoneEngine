#pragma once
#ifdef USE_IMGUI
#include <d3d12.h>
#include <string>
#include <vector>
#include <memory>
#include "Graphics/Camera.h"
#include "AnimationEditorContext.h"
#include "AnimationEditorViewport.h"
#include "AnimationDopeSheet.h"
#include "AnimationInspector.h"

class SceneManager;
class AnimatorComponent;
class Object3D;
class GameObject;
class PrimitiveObject;

/// <summary>
/// アニメーションエディター全体を統括するファサードクラス
/// </summary>
class AnimationEditor {
public:
    AnimationEditor();
    ~AnimationEditor() = default;

    /// <summary>
    /// 内部サブコンポーネントを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// 編集中アニメーションおよび一時オーバーライドを反映してプレビュー姿勢を更新する
    /// </summary>
    void UpdateAnimationPosePreview(SceneManager* sceneManager);

    // --- UI描画 ---

    /// <summary>
    /// メインビューポートウィンドウを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有）</param>
    /// <param name="activeCamera">アクティブカメラへのポインタのポインタ（非所有）</param>
    /// <param name="renderTextureSrvHandle">プレビュー描画結果のGPUディスクリプタハンドル</param>
    void DrawMainView(SceneManager* sceneManager, Camera** activeCamera, D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle);

    /// <summary>
    /// ドープシート（タイムライン）UIを描画する
    /// </summary>
    void DrawDopeSheetUI(SceneManager* sceneManager);

    /// <summary>
    /// インスペクター（ボーンSRT・再生設定）UIを描画する
    /// </summary>
    void DrawInspectorUI(SceneManager* sceneManager);

    // --- 選択中ターゲットの設定 ---

    /// <summary>
    /// 編集対象のオブジェクトを設定する（非所有、未選択時はnullptr）
    /// </summary>
    void SetSelectedTargets(Object3D* obj, std::shared_ptr<GameObject> gameObj, PrimitiveObject* prim);

    // --- 状態管理 ---

    /// <summary>
    /// 対象モデルのスケルトンからボーン一覧と階層ツリーを再構築する
    /// </summary>
    void RefreshAnimationJointList(SceneManager* sceneManager);
    bool IsHovered() const;
    void SetHovered(bool hovered);
    bool& GetShowAnimEditor();
    void SetShowAnimEditor(bool show);
    bool IsAnimScenePushed() const;
    void SetAnimScenePushed(bool pushed);

    const std::string& GetSelectedJointName() const;
    void SetSelectedJointName(const std::string& name);
    const std::vector<std::string>& GetCurrentJointList() const;

    /// <summary>
    /// 現在の編集状態をUndoスタックへ保存する
    /// </summary>
    /// <param name="desc">操作内容の説明文字列</param>
    void PushAnimUndoState(const std::string& desc = "");

    /// <summary>
    /// Undoを実行して1つ前の状態へ戻す
    /// </summary>
    void PerformAnimUndo(SceneManager* sceneManager);

    /// <summary>
    /// Redoを実行して取り消した操作をやり直す
    /// </summary>
    void PerformAnimRedo(SceneManager* sceneManager);

    /// <summary>
    /// Undo/Redo履歴をすべてクリアする
    /// </summary>
    void ClearAnimUndoRedo();

    /// <summary>
    /// 現在対象となっているAnimatorComponentを取得する（見つからない場合はnullptr）
    /// </summary>
    AnimatorComponent* GetTargetAnimator(SceneManager* sceneManager);

    // --- サブコンポーネントアクセサ ---
    AnimationEditorContext* GetContext() { return context_.get(); }
    AnimationEditorViewport* GetViewport() { return viewport_.get(); }
    AnimationDopeSheet* GetDopeSheet() { return dopeSheet_.get(); }
    AnimationInspector* GetInspector() { return inspector_.get(); }

private:
    // 編集状態やクリップボード・Undo履歴を共有するコンテキスト
    std::unique_ptr<AnimationEditorContext> context_;
    // 3Dプレビューおよびボーン操作ギズモを担当するビューポート
    std::unique_ptr<AnimationEditorViewport> viewport_;
    // タイムライン上のキーフレーム編集を担当するドープシート
    std::unique_ptr<AnimationDopeSheet> dopeSheet_;
    // 数値入力・クリップ設定等を担当するインスペクター
    std::unique_ptr<AnimationInspector> inspector_;
};
#endif // USE_IMGUI
