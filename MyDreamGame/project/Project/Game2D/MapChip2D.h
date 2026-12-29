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
/// 2D配列でマップチップを管理し、PrimitiveObject(Box)で描画する
/// </summary>

class MapChip2D {
public:
    enum class ChipType : int {
        kNone = 0,  // 空気（何もなし）
        kBlock = 1, // ブロック（地面・壁）
        kDeathBlock = 2, // デスブロック（触れたら死ぬ）
        kGoal = 3,  // ゴール
        kCoin = 4,  // コイン
        kOneWayBlock = 5, // 一方向通行床
        kPlayerSpawn = 6, // プレイヤー初期位置
        kLift = 7,  // 動く足場（リフト）
        kRail = 8,  // リフトの移動レール
        kJumpBlock = 9, // ジャンプ台
        kRoomRespawn = 10, // 部屋用リスポーン地点
        kEnemy = 12, // 巡回する敵キャラクター
        kBreakableBlock = 13, // ダッシュ破壊ブロック
        kDashRecovery = 14, // ダッシュ回復ブロック
    };

    void Initialize(const std::string& mapFilePath);
    void Update();
    void Draw();

    // 指定座標のブロックを取得する
    BaseMapObject* GetBlock(int chipX, int chipY) const;

    // 指定座標のチップの種類を取得
    ChipType GetChipType(int chipX, int chipY) const;

    // ワールド座標 → チップ座標 変換
    int WorldToChipX(float worldX) const;
    int WorldToChipY(float worldY) const;

    // チップ座標 → ワールド座標（チップの左下） 変換
    float ChipToWorldX(int chipX) const;
    float ChipToWorldY(int chipY) const;

    // プレイヤー初期位置 (kPlayerSpawn) の取得
    bool HasPlayerSpawn() const;
    bool GetPlayerSpawnChipPosition(int& outX, int& outY) const;
    Vector3 GetPlayerSpawnWorldPosition(const Vector3& defaultPos = {2.0f, 5.0f, 0.0f}) const;

    // マップの寸法
    int GetWidth() const { return mapWidth_; }
    int GetHeight() const { return mapHeight_; }
    float GetChipSize() const { return chipSize_; }

    // マップサイズを動的に変更
    void Resize(int newWidth, int newHeight);

    // ヒエラルキー用
    std::vector<PrimitiveObject*> GetPrimitiveObjects();

    // チップを設定
    void SetChip(int x, int y, ChipType type);

    // チップを取得
    ChipType GetChip(int x, int y) const;

    // バケツ塗り（フラッドフィル）
    void BucketFill(int startX, int startY, ChipType targetType, ChipType replacementType);

    // マップをすべてクリア
    void ClearMap();

    // マップを再構築（初期のBuildMapを呼び出し）
    void ResetMap();

    // マップデータの動的再構築
    void RebuildChipObjects();

    // シミュレーション時の再構築抑制用
    void SetRebuildEnabled(bool enabled) { 
        isRebuildEnabled_ = enabled; 
        if (enabled) RebuildChipObjects(); 
    }

    bool SaveToFile(const std::string& filepath);
    bool LoadFromFile(const std::string& filepath);
    bool LoadFromStageName(const std::string& stageName);
    const std::string& GetCurrentFilePath() const { return currentFilePath_; }

    // 文字列ベースのマップデータ取得＆設定（リプレイ用）
    std::string GetMapDataAsString() const;
    bool LoadFromString(const std::string& data);

    // 境界線（ルームトリガー）データの管理 -> Roomに変更
    const std::vector<StageRoom>& GetRooms() const { return rooms_; }

    // 1. ルーム全体の一括設定（Undo/Redoや復元用）
    void SetRooms(const std::vector<StageRoom> &rooms) { rooms_ = rooms; }
    // 2. ルームの追加
    void AddRoom(const StageRoom &room) { rooms_.push_back(room); }
    // 3. ルームの削除（範囲外チェック付きで安全！）
    void RemoveRoom(int index) {
        if (index >= 0 && index < static_cast<int>(rooms_.size())) {
            rooms_.erase(rooms_.begin() + index);
        }
    }
    // 4. 指定した1つのルームを取得（エディタでの座標編集用）
    StageRoom &GetRoom(size_t index) { return rooms_.at(index); }
    
    // デフォルトルームの生成（マップサイズに基づいて自動生成）
    void GenerateDefaultRooms();
    
    // ルームデータの保存と読込
    bool SaveRoomsToFile(const std::string& filepath);
    bool LoadRoomsFromFile(const std::string& filepath);

    // 描画および動的更新対象のブロックリストを取得（動的当たり判定用）
    const std::vector<std::shared_ptr<BaseMapObject>>& GetUpdateBlocks() const { return updateBlocks_; }
    int GetTotalCoinCount() const;
    int GetCollectedCoinCount() const;
    void SaveCollectedCoins();
    void ClearSavedCoins();

    // 全ブロックのリセット（プレイヤー死亡・リトライ時）
    void ResetBlocks();
    void SaveInitialMapState() { initialMapData_ = mapData_; }

    enum ShaderPreset : int {
        kShaderStandard = 0,   // 通常シェーダー (Standard / LightingType 1)
        kShaderGem = 1,        // 宝石シェーダー (Gem / Crystal / LightingType 2)
        kShaderDustMiasma = 2  // モヤ・邪気シェーダー (Dust Miasma / LightingType 3)
    };

    enum TextureMappingMode : int {
        kMappingBox = 0,         // 通常 (各面に1枚画像をタイリング)
        kMappingSprite = 1,      // 1枚スプライト (各面にそのまま貼る)
        kMappingCrossNet = 2,    // 十字展開図 (3x4クロス展開図から各面をマッピング)
        kMappingCrossNet4x4 = 3  // 十字展開図 (4x4正方形・左右余白あり)
    };

    struct CustomBlockDef {
        int id = 100;
        std::string name = "New Custom Block";
        std::string type = "JumpBlock";
        nlohmann::json properties = nlohmann::json::object();
        Vector4 color = {1.0f, 1.0f, 1.0f, 1.0f};
        Vector3 scale = {1.0f, 1.0f, 1.0f};
        Vector3 rotation = {0.0f, 0.0f, 0.0f};
        std::string modelName = "";
        std::string textureName = "";
        std::string topTextureName = ""; // 上に同種ブロックがない場合（最上段）に使うテクスチャ
        int shaderMode = kShaderStandard;
        int textureMappingMode = kMappingBox;
    };

    const std::vector<CustomBlockDef>& GetCustomPalette() const { return customPalette_; }
    const std::vector<CustomBlockDef>& GetTemplatePalette() const { return templatePalette_; }

    void SetCustomPalette(const std::vector<CustomBlockDef>& palette) { customPalette_ = palette; }
    void AddCustomBlockDef(const CustomBlockDef& def) { customPalette_.push_back(def); }
    bool RemoveCustomBlockDef(int id);
    CustomBlockDef* FindCustomBlockDef(int id);
    const CustomBlockDef* FindCustomBlockDef(int id) const;

    void SetTemplatePalette(const std::vector<CustomBlockDef>& templates) { templatePalette_ = templates; }
    void AddTemplateBlockDef(const CustomBlockDef& def) { templatePalette_.push_back(def); }
    bool RemoveTemplateBlockDef(int id);
    CustomBlockDef* FindTemplateBlockDef(int id);
    const CustomBlockDef* FindTemplateBlockDef(int id) const;

    // テンプレートのグローバル保存/読込
    bool SaveTemplatesToFile(const std::string& filepath);
    bool LoadTemplatesFromFile(const std::string& filepath);

    // ステージ別ボス設定の取得/設定
    BossConfig& GetBossConfig() { return bossConfig_; }
    const BossConfig& GetBossConfig() const { return bossConfig_; }
    void SetBossConfig(const BossConfig& config) { bossConfig_ = config; }

public:
    void SetDirty() { isDirty_ = true; }
    void BuildMap();

private:
    bool IsTopBlockCell(int x, int y, ChipType type) const;
    std::shared_ptr<BaseMapObject> InstantiateBlock(int x, int y, ChipType type, int spanWidth, int spanHeight, class Primitive* boxPrimitive);
    void CreateChipObjects();

private:
    // マップデータ（左下が(0,0)）
    std::vector<std::vector<ChipType>> mapData_;
    std::vector<std::vector<ChipType>> initialMapData_;
    int mapWidth_ = 0;
    int mapHeight_ = 0;
    float chipSize_ = 1.0f; // 1チップのサイズ（ワールド座標）

    // ルームデータ（ワールド座標）
    std::vector<StageRoom> rooms_;

    std::unique_ptr<GameObject> boundaries_[4];
    void CreateBoundaries();

    // 実行時に生成される各種ブロックのインスタンス
    std::vector<std::vector<std::shared_ptr<BaseMapObject>>> activeBlocks_;
    
    // 更新・描画用のユニークなブロックリスト
    std::vector<std::shared_ptr<BaseMapObject>> updateBlocks_;

    // コインブロックのキャッシュ（所有権はupdateBlocks_が保持）
    std::vector<class CoinBlock*> coinBlocks_;

    // カスタムパレット（自作ブロック定義リスト）
    std::vector<CustomBlockDef> customPalette_;
    
    // テンプレートパレット（BasicToolsの設定用）
    std::vector<CustomBlockDef> templatePalette_;

    // 実行時の動的再構築用のキャッシュ
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle_{};

    bool isRebuildEnabled_ = true;
    bool isDirty_ = false;
    std::string currentFilePath_ = "";
    std::vector<Vector3> savedCoinPositions_;
    BossConfig bossConfig_{};
};
