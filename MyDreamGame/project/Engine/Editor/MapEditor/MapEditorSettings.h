#pragma once
#ifdef USE_IMGUI
#include <functional>

class SceneManager;
class MapEditorContext;
class MapEditorPalette;

/// <summary>
/// マップのサイズ変更・ステージファイルの保存と読み込み・各種マップ設定UIを描画するクラス
/// </summary>
class MapEditorSettings {
public:
    MapEditorSettings(MapEditorContext* context, MapEditorPalette* palette);
    ~MapEditorSettings() = default;

    /// <summary>
    /// マップ設定ウィンドウ（ステージファイル操作・リサイズ・パレット表示等）を描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <param name="showMapSettings">ウィンドウの表示フラグ</param>
    /// <param name="onSaveSceneConfig">シーン設定保存時に呼ばれるコールバック</param>
    /// <param name="onSelectionCleared">ツール選択解除時に呼ばれるコールバック</param>
    void Draw(
        SceneManager* sceneManager,
        bool& showMapSettings,
        const std::function<void()>& onSaveSceneConfig = nullptr,
        const std::function<void()>& onSelectionCleared = nullptr
    );

private:
    // ファイル名やサイズ入力状態を保持するコンテキスト（非所有）
    MapEditorContext* context_ = nullptr;
    // パレット描画およびキャッシュ管理を担うパレット（非所有）
    MapEditorPalette* palette_ = nullptr;
};
#endif // USE_IMGUI
