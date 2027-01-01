#pragma once
#ifdef USE_IMGUI
#include <string>
#include <vector>
#include <functional>
#include <d3d12.h>
#include <imgui.h>

class Model;

/// <summary>
/// モデルプレビュー描画用の投影済み三角形キャッシュデータ
/// </summary>
struct ModelPreviewTriangle {
    // プレビューボックス中心からのスクリーン相対座標（3頂点分、px）
    ImVec2 offset[3];
    // 各頂点のUVテクスチャ座標
    ImVec2 uv[3];
    // 簡易ライティング適用済みの塗りつぶし色
    ImU32 col = 0;
    // Zソート用の三角形平均奥行き値
    float avgZ = 0.0f;
};

/// <summary>
/// モデル選択モーダルに表示する1件分のモデル情報
/// </summary>
struct ModelSelectItem {
    // UI表示用のモデル名（拡張子なし）
    std::string displayName;
    // モデルファイルのディレクトリパス
    std::string directoryPath;
    // モデルファイル名（拡張子あり）
    std::string fileName;
    // モデルファイルのフルパス
    std::string fullPath;
    // ファイル拡張子（小文字）
    std::string extension;
    // 読み込み済みモデルへのポインタ（ModelManager所有、非所有）
    Model* modelPtr = nullptr;
    // サムネイル表示用テクスチャのGPUディスクリプタハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE textureGpuHandle = {};
    // テクスチャが有効かどうかのフラグ
    bool hasTexture = false;
    // モデル・テクスチャリソースの遅延読み込みが試行済みかどうかのフラグ
    bool isResourceLoaded = false;
    // 3Dメッシュプレビュー用の三角形キャッシュが生成済みかどうかのフラグ
    bool isPreviewGenerated = false;
    // プレビュー描画用にキャッシュされた三角形リスト
    std::vector<ModelPreviewTriangle> cachedTriangles;
};

/// <summary>
/// 3Dモデル一覧を検索・プレビューしながら選択できるモーダルダイアログクラス
/// </summary>
class ModelSelectModal {
public:
    ModelSelectModal();
    ~ModelSelectModal() = default;

    /// <summary>
    /// モデル一覧をスキャンしてモーダルを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// リソースディレクトリを再走査しモデル一覧を更新する
    /// </summary>
    void RefreshModelList();

    /// <summary>
    /// モーダルダイアログを描画し、モデル決定時にコールバックを呼び出す
    /// </summary>
    /// <param name="popupId">ImGuiポップアップ識別子</param>
    /// <param name="isOpen">モーダルの開閉状態（決定またはキャンセル時にfalseへ更新）</param>
    /// <param name="onSelect">モデル決定時に呼び出されるコールバック</param>
    void DrawModal(const char* popupId, bool& isOpen, const std::function<void(const ModelSelectItem&)>& onSelect);

    const std::vector<ModelSelectItem>& GetModelList() const { return modelList_; }

private:
    /// <summary>
    /// 対象モデルの3Dリソースとテクスチャを必要に応じて遅延読み込みする
    /// </summary>
    void EnsureModelLoaded(ModelSelectItem& item);

private:
    // スキャンされた選択候補モデルのリスト
    std::vector<ModelSelectItem> modelList_;
    // 名前検索フィルタ用の入力文字列バッファ
    char searchFilter_[128] = "";
    // 現在リスト内で選択されているモデルのインデックス（未選択時は-1）
    int selectedModelIdx_ = -1;
};
#endif // USE_IMGUI
