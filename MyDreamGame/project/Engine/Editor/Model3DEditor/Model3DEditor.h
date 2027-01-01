#pragma once
#ifdef USE_IMGUI
#include <d3d12.h>
#include <memory>
#include <vector>
#include "Model3DEditorContext.h"
#include "Model3DEditorViewport.h"
#include "Model3DEditorPalette.h"
#include "Model3DEditorInspector.h"

class SceneManager;
class Camera;

/// <summary>
/// 3Dモデルの配置ビューポート・アセットパレット・インスペクターUIを統括するエディタクラス
/// </summary>
class Model3DEditor {
public:
    Model3DEditor();
    ~Model3DEditor() = default;

    /// <summary>
    /// 共有コンテキスト・ビューポート・パレットを初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有、nullptr不可）</param>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// 配置済み3Dモデルおよびコンテキストの毎フレーム更新を行う
    /// </summary>
    void Update();

    /// <summary>
    /// 配置済み3Dモデル群を描画する
    /// </summary>
    /// <param name="drawGridFloor">3Dグリッド床を描画する場合はtrue</param>
    void Draw(bool drawGridFloor = false);

    // --- UI描画 ---

    /// <summary>
    /// 3Dモデル配置ビューポートウィンドウを描画する
    /// </summary>
    /// <param name="showViewport">ウィンドウの表示状態フラグ</param>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <param name="activeCamera">アクティブカメラポインタへの参照（非所有、nullptr可）</param>
    /// <param name="renderTextureSrvHandle">プレビュー描画結果のSRVハンドル</param>
    /// <param name="onActive">ビューポートがフォーカスされた際に呼ばれるコールバック</param>
    void DrawMainViewport(
        bool& showViewport,
        SceneManager* sceneManager,
        Camera** activeCamera,
        D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle,
        std::function<void()> onActive = nullptr
    );

    /// <summary>
    /// 配置可能な3Dモデル一覧パレットウィンドウを描画する
    /// </summary>
    /// <param name="showPalette">パレットウィンドウの表示状態フラグ</param>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    void DrawPalette(bool& showPalette, SceneManager* sceneManager);

    /// <summary>
    /// 選択中3DモデルのインスペクターUIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <returns>インスペクターが有効な描画を行った場合はtrue</returns>
    bool DrawInspectorUI(SceneManager* sceneManager);

    // --- 状態と表示制御 ---
    bool IsVisible() const { return isVisible_; }
    void SetVisible(bool visible) { isVisible_ = visible; }
    bool& GetVisibleRef() { return isVisible_; }

    bool IsHovered() const { return viewport_ ? viewport_->IsHovered() : false; }

    // --- サブコンポーネントアクセサ ---
    Model3DEditorContext* GetContext() { return context_; }
    Model3DEditorViewport* GetViewport() { return viewport_.get(); }
    Model3DEditorPalette* GetPalette() { return palette_.get(); }
    Model3DEditorInspector* GetInspector() { return inspector_.get(); }

    // --- シーン連携ヘルパー ---
    const std::vector<std::unique_ptr<PlacedObject3D>>& GetPlacedObjects() const {
        return context_->GetObjects();
    }
    PlacedObject3D* GetSelectedObject() const {
        return context_ ? context_->GetSelectedObject() : nullptr;
    }
    void SetSelectedObject(PlacedObject3D* obj) {
        if (context_) context_->SetSelectedObject(obj);
    }

private:
    // エディタUI全体の表示状態
    bool isVisible_ = true;

    // 配置データ本体を保持する共有コンテキスト（非所有、エディター非搭載ビルドとも共有）
    Model3DEditorContext* context_ = nullptr;
    // 3D配置ビューポートおよびギズモ操作を担うビュー
    std::unique_ptr<Model3DEditorViewport> viewport_;
    // モデル検索・ドラッグ＆ドロップ元パレットUI
    std::unique_ptr<Model3DEditorPalette> palette_;
    // 選択中オブジェクトのTransform・UV編集UI
    std::unique_ptr<Model3DEditorInspector> inspector_;
};
#endif // USE_IMGUI
