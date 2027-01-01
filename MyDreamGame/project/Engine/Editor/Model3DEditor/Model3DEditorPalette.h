#pragma once
#ifdef USE_IMGUI
#include <string>
#include <vector>
#include <d3d12.h>
#include <imgui.h>

class Model3DEditorContext;
class SceneManager;
class Model;

/// <summary>
/// 3Dモデルパレットのアイコンプレビュー描画用に投影済み三角形1枚分を保持する構造体
/// </summary>
struct PreviewTriangle {
    // 中心基準のスクリーン描画オフセット（3頂点、ピクセル）
    ImVec2 offset[3];
    // テクスチャUV座標（3頂点）
    ImVec2 uv[3];
    // シェーディング適用後の描画カラー
    ImU32 col = 0;
    // 奥行きソート用の平均Z値
    float avgZ = 0.0f;
};

/// <summary>
/// パレット上に表示する個別の3Dモデルアセット情報とプレビューキャッシュを保持する構造体
/// </summary>
struct ModelAssetItem {
    // パレット表示名
    std::string displayName;
    // resourcesからのモデルディレクトリ相対パス
    std::string directoryPath;
    // モデルファイル名
    std::string fileName;
    // モデルファイルのフルパス
    std::string fullPath;
    // ファイル拡張子（.obj / .gltf 等）
    std::string extension;
    // 読み込み済みモデルへのポインタ（非所有、未読込時はnullptr）
    Model* modelPtr = nullptr;
    // プレビュー描画に使うテクスチャのGPUディスクリプタハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE textureGpuHandle = {};
    // テクスチャが有効に読み込まれているかどうか
    bool hasTexture = false;
    // モデルおよびテクスチャの遅延ロードが完了しているかどうか
    bool isResourceLoaded = false;
    // サムネイル用の投影三角形キャッシュを生成済みかどうか
    bool isPreviewGenerated = false;
    // ソフトウェア投影で生成したサムネイル用三角形リスト
    std::vector<PreviewTriangle> cachedTriangles;
};

/// <summary>
/// 配置可能な3Dモデルの一覧表示・検索・ビューポートへのドラッグ＆ドロップ元を提供するパレットクラス
/// </summary>
class Model3DEditorPalette {
public:
    Model3DEditorPalette(Model3DEditorContext* context);
    ~Model3DEditorPalette() = default;

    /// <summary>
    /// パレット初期化としてモデルアセット一覧をスキャンする
    /// </summary>
    void Initialize();

    /// <summary>
    /// プロジェクト内の3Dモデルファイルを再スキャンして一覧を更新する
    /// </summary>
    void RefreshModelList();

    /// <summary>
    /// モデルパレットウィンドウ（検索・サムネイル一覧・配置/ファイル操作UI）を描画する
    /// </summary>
    /// <param name="showModelPalette">ウィンドウの表示状態フラグ</param>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    void Draw(bool& showModelPalette, SceneManager* sceneManager);

    const std::vector<ModelAssetItem>& GetModelList() const { return modelList_; }

private:
    /// <summary>
    /// 指定モデルアセットのリソース読込とサムネイル用プレビュー三角形生成を遅延実行する
    /// </summary>
    void EnsureModelLoaded(ModelAssetItem& item);

private:
    // 配置・ファイル操作を委譲する共有コンテキスト（非所有）
    Model3DEditorContext* context_ = nullptr;
    // スキャンされた配置可能モデルアセットの一覧
    std::vector<ModelAssetItem> modelList_;
    // モデル名検索用のフィルタ入力文字列
    char searchFilter_[128] = "";
    // パレット上で選択中のモデルインデックス（未選択時は-1）
    int selectedModelIdx_ = -1;

    // --- JSONレベルデータファイル管理 ---
    // 保存用ファイル名入力バッファ
    char saveFileNameBuf_[128] = "placed_models";
    // レベルファイルコンボボックスの現在選択インデックス（未選択時は-1）
    int selectedFileComboIdx_ = -1;
};
#endif // USE_IMGUI

