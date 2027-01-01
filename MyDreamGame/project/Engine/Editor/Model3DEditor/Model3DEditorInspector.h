#pragma once
#ifdef USE_IMGUI
#include "Model3DEditorContext.h"
#include "Editor/Common/SpriteSelectModal.h"

class SceneManager;

/// <summary>
/// 選択中の配置3DモデルのTransform・マテリアル・UV・ファイル管理UIを描画するクラス
/// </summary>
class Model3DEditorInspector {
public:
    Model3DEditorInspector(Model3DEditorContext* context);
    ~Model3DEditorInspector() = default;

    /// <summary>
    /// 選択中3DオブジェクトのインスペクターUIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <returns>インスペクターのUIを描画した場合はtrue（未選択時はfalse）</returns>
    bool Draw(SceneManager* sceneManager);

    /// <summary>
    /// レベルデータJSONの新規作成・読み込み・保存・削除UIセクションを描画する
    /// </summary>
    void DrawFileManagementSection();

private:
    // 配置オブジェクトと履歴を管理する共有コンテキスト（非所有）
    Model3DEditorContext* context_ = nullptr;
    // パラメータ連続編集開始時に保持するUndo登録用スナップショット
    Model3DEditorContext::Model3DEditorSnapshot preEditSnapshot_;
    // オブジェクト名入力バッファ
    char nameBuf_[128] = "";
    // 上書きテクスチャパス入力バッファ
    char texBuf_[256] = "";
    // 保存用レベルファイル名入力バッファ
    char saveFileNameBuf_[128] = "placed_models";
    // レベルファイルコンボボックスの現在選択インデックス（未選択時は-1）
    int selectedFileComboIdx_ = -1;
    // 入力バッファ同期用に記憶している前回選択オブジェクトID
    uint64_t lastSelectedObjId_ = 0;
    // テクスチャ選択用のモーダルダイアログ
    std::unique_ptr<SpriteSelectModal> spriteSelectModal_;
    // テクスチャ選択モーダルを開いているかどうか
    bool isSpriteModalOpen_ = false;
    // パス入力テキストボックスがアクティブに編集中かどうか
    bool isPathInputActive_ = false;
};
#endif // USE_IMGUI
