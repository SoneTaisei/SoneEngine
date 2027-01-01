#pragma once
#ifdef USE_IMGUI
#include <string>
#include <vector>
#include <functional>
#include <d3d12.h>
#include <imgui.h>

/// <summary>
/// スプライト（テクスチャ）選択モーダルに表示する1件分の画像情報
/// </summary>
struct SpriteSelectItem {
    // UI表示用のファイル名（拡張子なし）
    std::string displayName;
    // 画像ファイルのディレクトリパス
    std::string directoryPath;
    // 画像ファイル名（拡張子あり）
    std::string fileName;
    // 画像ファイルのフルパス
    std::string fullPath;
    // ファイル拡張子（小文字）
    std::string extension;
    // サブディレクトリに基づく分類カテゴリ名
    std::string subCategory;
    // サムネイル表示用テクスチャのGPUディスクリプタハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE textureGpuHandle = {};
    // テクスチャの読み込みに成功したかどうかのフラグ
    bool hasTexture = false;
    // テクスチャリソースの遅延読み込みが試行済みかどうかのフラグ
    bool isResourceLoaded = false;
};

/// <summary>
/// スプライト・テクスチャ一覧をカテゴリや名前で絞り込み選択できるモーダルダイアログクラス
/// </summary>
class SpriteSelectModal {
public:
    SpriteSelectModal();
    ~SpriteSelectModal() = default;

    /// <summary>
    /// スプライト一覧をスキャンしてモーダルを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// スプライトディレクトリを再走査し一覧とカテゴリリストを更新する
    /// </summary>
    void RefreshSpriteList();

    /// <summary>
    /// モーダルダイアログを描画し、テクスチャ決定時にコールバックを呼び出す
    /// </summary>
    /// <param name="popupId">ImGuiポップアップ識別子</param>
    /// <param name="isOpen">モーダルの開閉状態（決定またはキャンセル時にfalseへ更新）</param>
    /// <param name="onSelect">決定時にファイルパスを渡して呼び出されるコールバック（選択解除時は空文字列）</param>
    void DrawModal(const char* popupId, bool& isOpen, const std::function<void(const std::string&)>& onSelect);

    const std::vector<SpriteSelectItem>& GetSpriteList() const { return spriteList_; }
    const std::vector<std::string>& GetCategories() const { return categories_; }

private:
    /// <summary>
    /// 対象スプライトのテクスチャを必要に応じて遅延読み込みする
    /// </summary>
    void EnsureTextureLoaded(SpriteSelectItem& item);

private:
    // スキャンされた選択候補スプライトのリスト
    std::vector<SpriteSelectItem> spriteList_;
    // 絞り込み用のカテゴリ名一覧（先頭は"すべて (All)"）
    std::vector<std::string> categories_;
    // 名前検索フィルタ用の入力文字列バッファ
    char searchFilter_[128] = "";
    // 現在選択中のカテゴリインデックス（0: すべて）
    int selectedCategoryIdx_ = 0;
    // 現在リスト内で選択されているスプライトのインデックス（未選択時は-1）
    int selectedSpriteIdx_ = -1;
};
#endif // USE_IMGUI
