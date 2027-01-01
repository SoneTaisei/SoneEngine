#pragma once
#ifdef USE_IMGUI
#include <functional>
#include <string>
#include <vector>
#include <unordered_map>
#include <d3d12.h>
#include <imgui.h>

class SceneManager;
class MapEditorContext;
class Model;

/// <summary>
/// マップチップのアイコンプレビュー描画用に投影済み三角形1枚分を保持する構造体
/// </summary>
struct MapChipPreviewTriangle {
    // 中心基準のスクリーン描画オフセット（3頂点、ピクセル）
    ImVec2 offset[3];
    // テクスチャUV座標（3頂点）
    ImVec2 uv[3];
    // 頂点・シェーディング適用後の描画カラー
    ImU32 col = 0;
    // 奥行きソート用の平均Z値
    float avgZ = 0.0f;
};

/// <summary>
/// パレットの3Dモデルアイコン投影キャッシュを一意に識別するキー構造体
/// </summary>
struct MapChipPreviewCacheKey {
    // プレビュー対象モデルへのポインタ（非所有）
    Model* modelPtr = nullptr;
    // パック済みカラー値（0xAABBGGRR等）
    uint32_t colorHex = 0;
    // 拡大率の整数表現（100で1.0倍）
    int scaleInt = 100;

    bool operator==(const MapChipPreviewCacheKey& other) const {
        return modelPtr == other.modelPtr &&
               colorHex == other.colorHex &&
               scaleInt == other.scaleInt;
    }
};

/// <summary>
/// MapChipPreviewCacheKey用のハッシュ関数オブジェクト
/// </summary>
struct MapChipPreviewCacheKeyHash {
    size_t operator()(const MapChipPreviewCacheKey& k) const {
        size_t h1 = std::hash<void*>()(k.modelPtr);
        size_t h2 = std::hash<uint32_t>()(k.colorHex);
        size_t h3 = std::hash<int>()(k.scaleInt);
        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};

/// <summary>
/// ブロック種別ごとに解決済みのモデルおよびテクスチャGPUハンドルを保持するキャッシュ項目
/// </summary>
struct MapChipResourceCacheItem {
    // プレビュー描画に使うモデル（非所有、未解決時はnullptr）
    Model* model = nullptr;
    // 側面・標準テクスチャのGPUディスクリプタハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE texGpuHandle = {};
    // 標準テクスチャが有効に読み込まれているかどうか
    bool hasTexture = false;
    // 上面用テクスチャのGPUディスクリプタハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE topTexGpuHandle = {};
    // 上面用テクスチャが有効に読み込まれているかどうか
    bool hasTopTexture = false;
};

/// <summary>
/// 配置するブロックツールのパレットUIおよび新規ブロッククラス作成ダイアログを描画するクラス
/// </summary>
class MapEditorPalette {
public:
    MapEditorPalette(MapEditorContext* context);
    ~MapEditorPalette() = default;

    /// <summary>
    /// ブロックツールパレットと新規ブロッククラス生成・削除ポップアップUIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <param name="onSelectionCleared">ツール切り替え等により選択解除を通知するコールバック</param>
    void Draw(SceneManager* sceneManager, const std::function<void()>& onSelectionCleared = nullptr);

    /// <summary>
    /// プレビュー用の3D投影キャッシュとリソースキャッシュをクリアする
    /// </summary>
    void ClearPreviewCache() {
        previewCache_.clear();
        resourceCache_.clear();
    }

private:
    // 選択中ツールIDなどを共有するマップエディタコンテキスト（非所有）
    MapEditorContext* context_ = nullptr;
    // 削除確認ポップアップで対象となっているカスタムツールID（未選択時は-1）
    int toolToDelete_ = -1;
    // カスタムツール削除確認ポップアップを開くかどうか
    bool openDeletePopup_ = false;
    // 削除確認ポップアップで対象となっているテンプレートツールID（未選択時は-1）
    int templateToDelete_ = -1;
    // テンプレート削除確認ポップアップを開くかどうか
    bool openDeleteTemplatePopup_ = false;
    // 削除時に生成済みブロッククラスのソースファイルも削除するかどうか
    bool deleteClassSourceFiles_ = true;

    // --- 新規ブロッククラス作成モーダル用 ---
    // 新規ブロッククラス作成モーダルを開くかどうか
    bool openCreateBlockPopup_ = false;
    // 入力中の新規C++クラス名バッファ
    char newClassNameBuf_[128] = "JumpBlock";
    // 入力中のエディタ表示名バッファ
    char newDisplayNameBuf_[128] = "Jump";
    // ブロックの挙動種別（0:通常, 1:すり抜け, 2:ダメージ, 3:ゴール, 4:トリガー）
    int newBlockBehaviorType_ = 0;
    // 新規ブロックの初期描画色（RGBA、各要素0.0〜1.0）
    float newBlockColor_[4] = { 0.4f, 0.7f, 0.9f, 1.0f };
    // ブロッククラス生成処理の結果メッセージ
    std::string createResultStatus_ = "";
    // ブロッククラス生成結果ポップアップを表示するかどうか
    bool showCreateResultPopup_ = false;

    // --- プレビュー描画キャッシュ ---
    // モデル・色・スケールごとの投影済み三角形リストキャッシュ
    std::unordered_map<MapChipPreviewCacheKey, std::vector<MapChipPreviewTriangle>, MapChipPreviewCacheKeyHash> previewCache_;
    // リソースキーごとの解決済みモデル・テクスチャキャッシュ
    std::unordered_map<std::string, MapChipResourceCacheItem> resourceCache_;
};
#endif // USE_IMGUI

