#pragma once
#ifdef USE_IMGUI
#include <d3d12.h>
#include <functional>

class SceneManager;
class Camera;
class MapEditorContext;

/// <summary>
/// マップチップのプレビューキャンバス描画とマウスによる配置・範囲選択・ルーム操作を処理するクラス
/// </summary>
class MapEditorCanvas {
public:
    MapEditorCanvas(MapEditorContext* context);
    ~MapEditorCanvas() = default;

    /// <summary>
    /// マップチップ編集キャンバスウィンドウを描画し、グリッド編集入力を処理する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <param name="activeCamera">アクティブカメラポインタへの参照（非所有、nullptr可）</param>
    /// <param name="renderTextureSrvHandle">プレビュー描画結果のSRVハンドル</param>
    /// <param name="isMapEditorVisible">ウィンドウの表示状態フラグ</param>
    /// <param name="isMapEditorHovered">キャンバス上へのマウスホバー状態出力先</param>
    /// <param name="onTabActive">ウィンドウがフォーカスされた際に実行するコールバック</param>
    void Draw(
        SceneManager* sceneManager,
        Camera** activeCamera,
        D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle,
        bool& isMapEditorVisible,
        bool& isMapEditorHovered,
        const std::function<void()>& onTabActive = nullptr
    );

private:
    // 編集状態と履歴を共有するコンテキスト（非所有）
    MapEditorContext* context_ = nullptr;
};
#endif // USE_IMGUI
