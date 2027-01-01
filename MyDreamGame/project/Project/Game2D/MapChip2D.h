#pragma once
#include "GameObject/PrimitiveObject.h"
#include "Resource/Primitive/PrimitiveManager.h"
#include "Core/Utility/Structs.h"
#include <vector>
#include <memory>
#include <nlohmann/json.hpp>
#include "Blocks/BaseBlock.h"
#include "Boss/BossConfig.h"

/// <summary>
/// 2Dスクロールゲーム用マップクラス
/// 2D配列でマップチップを管理し、ブロックやギミックの生成・更新・描画を行う
/// </summary>
class MapChip2D {
public:
    /// <summary>
    /// マップチップの種類を表す列挙型
    /// </summary>
    enum class ChipType : int {
        kNone = 0,            // 空気（何もなし）
        kBlock = 1,           // ブロック（地面・壁）
        kDeathBlock = 2,      // デスブロック（触れると死亡）
        kGoal = 3,            // ゴール
        kCoin = 4,            // コイン
        kOneWayBlock = 5,     // 一方向通行床
        kPlayerSpawn = 6,     // プレイヤー初期位置
        kLift = 7,            // 動く足場（リフト）
        kRail = 8,            // リフトの移動レール
        kJumpBlock = 9,       // ジャンプ台
        kRoomRespawn = 10,    // 部屋用リスポーン地点
        kEnemy = 12,          // 巡回する敵キャラクター
        kBreakableBlock = 13, // ダッシュ破壊ブロック
        kDashRecovery = 14,   // ダッシュ回復ブロック
    };

    /// <summary>
    /// マップファイルを読み込み、チップやテンプレートを初期化する
    /// </summary>
    /// <param name="mapFilePath">読み込むマップファイルのパス</param>
    void Initialize(const std::string& mapFilePath);

    /// <summary>
    /// 配置済みブロックの更新と遅延再構築を行う
    /// </summary>
    void Update();

    /// <summary>
    /// 視錐台カリングを行いながら全ブロックを描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// 指定チップ座標のブロックインスタンスを取得する
    /// </summary>
    /// <param name="chipX">X方向のチップインデックス</param>
    /// <param name="chipY">Y方向のチップインデックス</param>
    /// <returns>ブロックへの非所有ポインタ（範囲外や未配置時はnullptr）</returns>
    BaseMapObject* GetBlock(int chipX, int chipY) const;

    /// <summary>
    /// 指定チップ座標のチップ種別を取得する
    /// </summary>
    /// <param name="chipX">X方向のチップインデックス</param>
    /// <param name="chipY">Y方向のチップインデックス</param>
    /// <returns>チップ種別（範囲外時はkNone）</returns>
    ChipType GetChipType(int chipX, int chipY) const;

    /// <summary>
    /// ワールドX座標をチップXインデックスへ変換する
    /// </summary>
    int WorldToChipX(float worldX) const;

    /// <summary>
    /// ワールドY座標をチップYインデックスへ変換する
    /// </summary>
    int WorldToChipY(float worldY) const;

    /// <summary>
    /// チップXインデックスをチップ左端のワールドX座標へ変換する
    /// </summary>
    float ChipToWorldX(int chipX) const;

    /// <summary>
    /// チップYインデックスをチップ下端のワールドY座標へ変換する
    /// </summary>
    float ChipToWorldY(int chipY) const;

    /// <summary>
    /// マップ上にプレイヤー初期位置が設定されているか判定する
    /// </summary>
    bool HasPlayerSpawn() const;

    /// <summary>
    /// プレイヤー初期位置のチップ座標を取得する
    /// </summary>
    /// <param name="outX">見つかったX方向チップインデックスの出力先</param>
    /// <param name="outY">見つかったY方向チップインデックスの出力先</param>
    /// <returns>初期位置が存在すればtrue</returns>
    bool GetPlayerSpawnChipPosition(int& outX, int& outY) const;

    /// <summary>
    /// プレイヤー初期位置のワールド座標（チップ中心）を取得する
    /// </summary>
    /// <param name="defaultPos">初期位置が見つからない場合に返すデフォルト座標</param>
    /// <returns>スポーン地点のワールド座標</returns>
    Vector3 GetPlayerSpawnWorldPosition(const Vector3& defaultPos = {2.0f, 5.0f, 0.0f}) const;

    // --- マップ寸法取得 ---
    int GetWidth() const { return mapWidth_; }
    int GetHeight() const { return mapHeight_; }
    float GetChipSize() const { return chipSize_; }

    /// <summary>
    /// マップサイズを動的に変更し、既存データを保持したまま再構築する
    /// </summary>
    /// <param name="newWidth">新しい横幅（チップ数）</param>
    /// <param name="newHeight">新しい縦幅（チップ数）</param>
    void Resize(int newWidth, int newHeight);

    /// <summary>
    /// ヒエラルキー表示用のプリミティブ一覧を取得する
    /// </summary>
    std::vector<PrimitiveObject*> GetPrimitiveObjects();

    /// <summary>
    /// 指定チップ座標にチップ種別を設定し、再構築フラグを立てる
    /// </summary>
    void SetChip(int x, int y, ChipType type);

    /// <summary>
    /// 指定チップ座標のチップ種別を取得する（範囲外時はkNone）
    /// </summary>
    ChipType GetChip(int x, int y) const;

    /// <summary>
    /// 指定座標から連続する同種チップを別種別で塗りつぶす（フラッドフィル）
    /// </summary>
    void BucketFill(int startX, int startY, ChipType targetType, ChipType replacementType);

    /// <summary>
    /// マップ全体を空気（kNone）でクリアして再構築する
    /// </summary>
    void ClearMap();

    /// <summary>
    /// 現在のファイルまたは初期マップ構築処理からマップを再読込・再構築する
    /// </summary>
    void ResetMap();

    /// <summary>
    /// 現在のマップデータからブロックオブジェクト群を動的に再生成する
    /// </summary>
    void RebuildChipObjects();

    /// <summary>
    /// シミュレーション中などに自動再構築の有効/無効を切り替える
    /// </summary>
    void SetRebuildEnabled(bool enabled) { 
        isRebuildEnabled_ = enabled; 
        if (enabled) RebuildChipObjects(); 
    }

    /// <summary>
    /// マップデータとルーム境界情報をファイルへ保存する
    /// </summary>
    bool SaveToFile(const std::string& filepath);

    /// <summary>
    /// ファイルからマップデータとルーム境界情報を読み込む
    /// </summary>
    bool LoadFromFile(const std::string& filepath);

    /// <summary>
    /// ステージ名からマップファイルパスを解決して読み込む
    /// </summary>
    bool LoadFromStageName(const std::string& stageName);
    const std::string& GetCurrentFilePath() const { return currentFilePath_; }

    /// <summary>
    /// リプレイ保存用にマップデータをJSON文字列として取得する
    /// </summary>
    std::string GetMapDataAsString() const;

    /// <summary>
    /// JSONまたはテキスト文字列からマップデータを復元する
    /// </summary>
    bool LoadFromString(const std::string& data);

    // --- ルーム管理 ---
    const std::vector<StageRoom>& GetRooms() const { return rooms_; }
    void SetRooms(const std::vector<StageRoom> &rooms) { rooms_ = rooms; }
    void AddRoom(const StageRoom &room) { rooms_.push_back(room); }

    /// <summary>
    /// 指定インデックスのルームを範囲チェック付きで削除する
    /// </summary>
    void RemoveRoom(int index) {
        if (index >= 0 && index < static_cast<int>(rooms_.size())) {
            rooms_.erase(rooms_.begin() + index);
        }
    }
    StageRoom &GetRoom(size_t index) { return rooms_.at(index); }

    /// <summary>
    /// マップ全体サイズに基づくデフォルトの1ルームを生成する
    /// </summary>
    void GenerateDefaultRooms();

    /// <summary>
    /// ルームデータをテキストファイルへ保存する
    /// </summary>
    bool SaveRoomsToFile(const std::string& filepath);

    /// <summary>
    /// テキストファイルからルームデータを読み込む
    /// </summary>
    bool LoadRoomsFromFile(const std::string& filepath);

    const std::vector<std::shared_ptr<BaseMapObject>>& GetUpdateBlocks() const { return updateBlocks_; }

    /// <summary>
    /// マップ内に配置されているコインの総数を取得する
    /// </summary>
    int GetTotalCoinCount() const;

    /// <summary>
    /// 現在回収済みのコイン数を取得する
    /// </summary>
    int GetCollectedCoinCount() const;

    /// <summary>
    /// 現在回収済みのコイン位置をルーム切替時のチェックポイント状態として保存する
    /// </summary>
    void SaveCollectedCoins();

    /// <summary>
    /// 保存されているコイン回収状態をクリアする
    /// </summary>
    void ClearSavedCoins();

    /// <summary>
    /// 死亡・リトライ時に全ブロックの状態を初期状態へリセットする
    /// </summary>
    void ResetBlocks();
    void SaveInitialMapState() { initialMapData_ = mapData_; }

    /// <summary>
    /// ブロック描画に使用するシェーダープリセット
    /// </summary>
    enum ShaderPreset : int {
        kShaderStandard = 0,   // 通常シェーダー (Standard / LightingType 1)
        kShaderGem = 1,        // 宝石シェーダー (Gem / Crystal / LightingType 2)
        kShaderDustMiasma = 2  // モヤ・邪気シェーダー (Dust Miasma / LightingType 3)
    };

    /// <summary>
    /// ボックスへのテクスチャ貼り付け方式
    /// </summary>
    enum TextureMappingMode : int {
        kMappingBox = 0,         // 通常 (各面に1枚画像をタイリング)
        kMappingSprite = 1,      // 1枚スプライト (各面にそのまま貼る)
        kMappingCrossNet = 2,    // 十字展開図 (3x4クロス展開図から各面をマッピング)
        kMappingCrossNet4x4 = 3  // 十字展開図 (4x4正方形・左右余白あり)
    };

    /// <summary>
    /// カスタムブロック・テンプレートブロックの定義情報
    /// </summary>
    struct CustomBlockDef {
        // ブロック識別ID（100未満はテンプレート、100以上はカスタム）
        int id = 100;
        // エディタ表示用のブロック名
        std::string name = "New Custom Block";
        // BlockFactoryで生成するクラス種別名
        std::string type = "JumpBlock";
        // ブロック固有パラメータを格納するJSONオブジェクト
        nlohmann::json properties = nlohmann::json::object();
        // ブロックの乗算カラー（RGBA）
        Vector4 color = {1.0f, 1.0f, 1.0f, 1.0f};
        // ローカル空間でのブロック拡大率
        Vector3 scale = {1.0f, 1.0f, 1.0f};
        // ローカル空間での回転角（ラジアン）
        Vector3 rotation = {0.0f, 0.0f, 0.0f};
        // 使用する3Dモデル名またはパス（空の場合はボックスプリミティブを使用）
        std::string modelName = "";
        // 通常面に適用するテクスチャパス
        std::string textureName = "";
        // 上に同種ブロックがない最上段セルに適用するテクスチャパス
        std::string topTextureName = "";
        // 適用するシェーダープリセット（ShaderPreset値）
        int shaderMode = kShaderStandard;
        // テクスチャマッピング方式（TextureMappingMode値）
        int textureMappingMode = kMappingBox;
    };

    const std::vector<CustomBlockDef>& GetCustomPalette() const { return customPalette_; }
    const std::vector<CustomBlockDef>& GetTemplatePalette() const { return templatePalette_; }

    void SetCustomPalette(const std::vector<CustomBlockDef>& palette) { customPalette_ = palette; }
    void AddCustomBlockDef(const CustomBlockDef& def) { customPalette_.push_back(def); }

    /// <summary>
    /// 指定IDのカスタムブロック定義をパレットから削除する
    /// </summary>
    bool RemoveCustomBlockDef(int id);

    /// <summary>
    /// 指定IDのカスタムブロック定義を検索する
    /// </summary>
    /// <returns>見つかった定義への非所有ポインタ（存在しない場合はnullptr）</returns>
    CustomBlockDef* FindCustomBlockDef(int id);

    /// <summary>
    /// 指定IDのカスタムブロック定義を検索する（読み取り専用）
    /// </summary>
    /// <returns>見つかった定義への非所有ポインタ（存在しない場合はnullptr）</returns>
    const CustomBlockDef* FindCustomBlockDef(int id) const;

    void SetTemplatePalette(const std::vector<CustomBlockDef>& templates) { templatePalette_ = templates; }
    void AddTemplateBlockDef(const CustomBlockDef& def) { templatePalette_.push_back(def); }

    /// <summary>
    /// 指定IDのテンプレートブロック定義をパレットから削除する
    /// </summary>
    bool RemoveTemplateBlockDef(int id);

    /// <summary>
    /// 指定IDのテンプレートブロック定義を検索する
    /// </summary>
    /// <returns>見つかった定義への非所有ポインタ（存在しない場合はnullptr）</returns>
    CustomBlockDef* FindTemplateBlockDef(int id);

    /// <summary>
    /// 指定IDのテンプレートブロック定義を検索する（読み取り専用）
    /// </summary>
    /// <returns>見つかった定義への非所有ポインタ（存在しない場合はnullptr）</returns>
    const CustomBlockDef* FindTemplateBlockDef(int id) const;

    /// <summary>
    /// テンプレートパレットをJSONファイルへ保存する
    /// </summary>
    bool SaveTemplatesToFile(const std::string& filepath);

    /// <summary>
    /// JSONファイルからテンプレートパレットを読み込む
    /// </summary>
    bool LoadTemplatesFromFile(const std::string& filepath);

    // --- ボス設定 ---
    BossConfig& GetBossConfig() { return bossConfig_; }
    const BossConfig& GetBossConfig() const { return bossConfig_; }
    void SetBossConfig(const BossConfig& config) { bossConfig_ = config; }

public:
    void SetDirty() { isDirty_ = true; }

    /// <summary>
    /// コード定義のデフォルトステージレイアウトでマップ配列を構築する
    /// </summary>
    void BuildMap();

private:
    // 指定セルの上隣が同種ブロックでない（最上段である）か判定する
    bool IsTopBlockCell(int x, int y, ChipType type) const;
    // 指定スパンと設定からブロックインスタンスを生成・初期化する
    std::shared_ptr<BaseMapObject> InstantiateBlock(int x, int y, ChipType type, int spanWidth, int spanHeight, class Primitive* boxPrimitive);
    // チップ配置からブロックオブジェクト群を生成する
    void CreateChipObjects();

private:
    // --- マップ・ルームデータ ---
    // マップチップの2次元配列（左下が(0,0)、[y][x]の順）
    std::vector<std::vector<ChipType>> mapData_;
    // リトライ復元用に保持する初期マップ配列
    std::vector<std::vector<ChipType>> initialMapData_;
    // マップの横幅（チップ数）
    int mapWidth_ = 0;
    // マップの縦幅（チップ数）
    int mapHeight_ = 0;
    // 1チップあたりのサイズ（ワールド座標単位）
    float chipSize_ = 1.0f;

    // ステージ内のルーム境界リスト（ワールド座標）
    std::vector<StageRoom> rooms_;

    // マップ外周（上下左右）の見えない壁コライダー用オブジェクト
    std::unique_ptr<GameObject> boundaries_[4];
    // 外周コライダーを生成・更新する
    void CreateBoundaries();

    // --- ブロックインスタンス・パレット ---
    // 各セルに対応するブロックインスタンスの2次元参照テーブル
    std::vector<std::vector<std::shared_ptr<BaseMapObject>>> activeBlocks_;
    // 更新および描画対象のユニークなブロックリスト
    std::vector<std::shared_ptr<BaseMapObject>> updateBlocks_;
    // コインブロックのキャッシュ（所有権はupdateBlocks_が保持）
    std::vector<class CoinBlock*> coinBlocks_;

    // ユーザー定義のカスタムブロックパレット
    std::vector<CustomBlockDef> customPalette_;
    // 基本ツール用のテンプレートブロックパレット
    std::vector<CustomBlockDef> templatePalette_;

    // --- 描画キャッシュ・状態管理 ---
    // 動的再構築時にブロック生成へ渡すD3D12デバイス
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    // デフォルト白色テクスチャのGPUデスクリプタハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle_{};

    // ブロックの動的再構築を許可するフラグ
    bool isRebuildEnabled_ = true;
    // チップ変更後に次フレームでオブジェクトを再構築するためのダーティフラグ
    bool isDirty_ = false;
    // 現在読み込まれているマップファイルのパス
    std::string currentFilePath_ = "";
    // チェックポイント通過時に保存された回収済みコインの初期ワールド座標リスト
    std::vector<Vector3> savedCoinPositions_;
    // ステージ固有のボス設定データ
    BossConfig bossConfig_{};
};
