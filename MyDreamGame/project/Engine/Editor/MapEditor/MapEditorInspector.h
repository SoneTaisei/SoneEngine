#pragma once
#ifdef USE_IMGUI

class SceneManager;
class MapEditorContext;

/// <summary>
/// マップエディタで選択中のテンプレート・カスタムブロック定義のプロパティ編集UIを描画するクラス
/// </summary>
class MapEditorInspector {
public:
    MapEditorInspector(MapEditorContext* context);
    ~MapEditorInspector() = default;

    /// <summary>
    /// 選択中ツールのブロック定義に対するインスペクターUIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <returns>インスペクターのUIを描画した場合はtrue（対象外または未選択時はfalse）</returns>
    bool Draw(SceneManager* sceneManager);

private:
    // 選択中ツールIDを保持するマップエディタコンテキスト（非所有）
    MapEditorContext* context_ = nullptr;
};
#endif // USE_IMGUI
