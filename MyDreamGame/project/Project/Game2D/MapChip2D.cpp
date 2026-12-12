#include "MapChip2D.h"
#include "Renderer/DirectXCommon/DirectXCommon.h"
#include "Core/Utility/TransformFunctions.h"
#include "Graphics/TextureManager.h"
#include <fstream>
#include <sstream>
#include "Blocks/BaseBlock/NormalBlock.h"
#include "Blocks/BaseBlock/DeathBlock.h"
#include "Blocks/BaseBlock/GoalBlock.h"
#include "Blocks/BaseBlock/CoinBlock.h"
#include "Blocks/BaseBlock/OneWayBlock.h"
#include "Blocks/BaseBlock/LiftBlock.h"
#include "Blocks/BaseBlock/RailBlock.h"
#include "Blocks/BaseBlock/JumpBlock.h"
#include "Blocks/BaseBlock/PatrolEnemyBlock.h"
#include "Blocks/BaseBlock/BreakableBlock.h"
#include "Blocks/BaseBlock/DashRecovery.h"
#include "Blocks/FallBlock.h"
#include "Blocks/BlockFactory.h"
#include <algorithm>
#include <filesystem>
#include <string>
#include "Resource/Model/ModelManager.h"
#include "Graphics/CameraManager.h"
#include "Component/ColliderComponent.h"
#include "Collision/CollisionManager.h"
#ifdef USE_IMGUI
#include "Editor/EditorManager/EditorManager.h"
#endif
#include "Editor/Replay/ReplayManager.h"

void MapChip2D::Initialize(const std::string& mapFilePath) {
    device_ = DirectXCommon::GetInstance()->GetDevice();
    currentFilePath_ = mapFilePath;

    // デフォルトテクスチャのロード
    
    uint32_t texHandle = TextureManager::GetInstance()->Load("resources/Object/School/human/white.png");
    gpuHandle_ = TextureManager::GetInstance()->GetGpuHandle(texHandle);

    // テンプレートの読み込み（なければデフォルト生成して保存）
    if (!LoadTemplatesFromFile("resources/json/shared/templates_config.json") || templatePalette_.empty()) {
        templatePalette_.clear();
        auto addTemplate = [&](int id, const std::string& name, const std::string& type, Vector4 color, nlohmann::json props, const std::string& tex = "") {
            CustomBlockDef def;
            def.id = id;
            def.name = name;
            def.type = type;
            def.color = color;
            def.properties = props;
            def.textureName = tex;
            templatePalette_.push_back(def);
        };
        addTemplate(1, "Block", "NormalBlock", {0.3f, 0.7f, 0.3f, 1.0f}, nlohmann::json::object());
        addTemplate(2, "Death", "DeathBlock", {1.0f, 0.2f, 0.2f, 1.0f}, nlohmann::json::object());
        nlohmann::json goalProps;
        goalProps["floatAmplitude"] = 0.25f;
        goalProps["floatSpeed"] = 2.0f;
        addTemplate(3, "Goal", "GoalBlock", {0.8f, 0.2f, 0.8f, 1.0f}, goalProps); // 紫色に変更
        addTemplate(4, "Coin", "CoinBlock", {1.0f, 0.8f, 0.0f, 1.0f}, nlohmann::json::object());
        addTemplate(5, "OneWay", "OneWayBlock", {0.4f, 0.8f, 0.8f, 1.0f}, nlohmann::json::object());
        
        nlohmann::json liftProps;
        liftProps["speedForward"] = 6.0f;
        liftProps["speedBackward"] = 3.0f;
        liftProps["waitTime"] = 1.0f;
        liftProps["acceleration"] = 2.0f;
        liftProps["inertiaTime"] = 0.5f;
        addTemplate(7, "Lift", "LiftBlock", {0.9f, 0.6f, 0.1f, 1.0f}, liftProps);
        
        addTemplate(8, "Rail", "RailBlock", {0.7f, 0.7f, 0.7f, 1.0f}, nlohmann::json::object());
        
        nlohmann::json jumpProps;
        jumpProps["jumpVelocityVertical"] = 15.0f;
        jumpProps["jumpVelocityHorizontal"] = 15.0f;
        addTemplate(9, "Jump", "JumpBlock", {1.0f, 0.5f, 0.0f, 1.0f}, jumpProps);

        nlohmann::json enemyProps;
        enemyProps["moveSpeed"] = 2.5f;
        addTemplate(12, "Enemy", "PatrolEnemyBlock", {1.0f, 1.0f, 1.0f, 1.0f}, enemyProps, "Object/Original/enemy/monsterBall.png");

        nlohmann::json fallProps;
        fallProps["shakeDuration"] = 0.28f;
        fallProps["shakeIntensity"] = 0.08f;
        fallProps["sinkAmount"] = 0.12f;
        fallProps["gravity"] = -32.0f;
        fallProps["terminalVelocity"] = -28.0f;
        fallProps["stopOnGround"] = true;
        fallProps["respawnTime"] = 0.0f;
        addTemplate(15, "FallBlock", "FallBlock", {0.189f, 0.448f, 0.168f, 1.0f}, fallProps);

        SaveTemplatesToFile("resources/json/shared/templates_config.json");
    }

    // 保存ファイルがあれば読込み、なければ初期構築して保存する
    if (!LoadFromFile(mapFilePath)) {
        BuildMap();
        GenerateDefaultRooms();
        SaveToFile(mapFilePath);
    }

    // 古いファイル等で CustomPalette が空の場合、テンプレートのブロックを CustomBlocks として登録する
    if (customPalette_.empty()) {
        for (const auto& def : templatePalette_) {
            CustomBlockDef newDef = def;
            newDef.id = 100 + static_cast<int>(customPalette_.size());
            newDef.name = "Custom " + def.name;
            customPalette_.push_back(newDef);
        }
    }
}

void MapChip2D::Update() {
    if (isDirty_) {
        RebuildChipObjects();
        isDirty_ = false;
    }

    for (auto it = updateBlocks_.begin(); it != updateBlocks_.end();) {
        if (*it) {
            (*it)->Update();
            if ((*it)->IsDestroyed()) {
                // Remove from mapData_ and activeBlocks_
                for (int y = 0; y < mapHeight_; ++y) {
                    for (int x = 0; x < mapWidth_; ++x) {
                        if (activeBlocks_[y][x] == *it) {
                            activeBlocks_[y][x].reset();
                            mapData_[y][x] = ChipType::kNone;
                        }
                    }
                }
                it = updateBlocks_.erase(it);
            } else {
                ++it;
            }
        } else {
            it = updateBlocks_.erase(it);
        }
    }
}

void MapChip2D::Draw() {
    auto cameraMgr = CameraManager::GetInstance();
    Matrix4x4 vp = TransformFunctions::Multiply(cameraMgr->GetCullingViewMatrix(), cameraMgr->GetCullingProjectionMatrix());
    
    std::array<Vector4, 6> planes;
    TransformFunctions::ExtractFrustumPlanes(vp, planes);

    for (const auto& block : updateBlocks_) {
        if (block) {
            Vector3 center = {0, 0, 0};
            float radius = 0.0f;
            bool shouldCheck = false;

            if (block->GetGameObject()) {
                if (auto* tc = block->GetGameObject()->GetComponent<TransformComponent>()) {
                    center = tc->GetPosition();
                    Vector3 scale = tc->GetScale();
                    radius = (std::max)({scale.x, scale.y, scale.z}) * 2.0f; // Safe radius
                    shouldCheck = true;
                }
            }

            if (shouldCheck) {
                if (!TransformFunctions::IsSphereInFrustum(center, radius, planes)) {
                    continue; // 視錐台の外なので描画スキップ
                }
            }

            block->Draw();
        }
    }
}

BaseMapObject* MapChip2D::GetBlock(int chipX, int chipY) const {
    if (chipX < 0 || chipX >= mapWidth_ || chipY < 0 || chipY >= mapHeight_) {
        return nullptr;
    }
    return activeBlocks_[chipY][chipX].get();
}

MapChip2D::ChipType MapChip2D::GetChipType(int chipX, int chipY) const {
    return GetChip(chipX, chipY);
}

int MapChip2D::WorldToChipX(float worldX) const {
    return static_cast<int>(std::floor(worldX / chipSize_));
}

int MapChip2D::WorldToChipY(float worldY) const {
    return static_cast<int>(std::floor(worldY / chipSize_));
}

float MapChip2D::ChipToWorldX(int chipX) const {
    return static_cast<float>(chipX) * chipSize_;
}

float MapChip2D::ChipToWorldY(int chipY) const {
    return static_cast<float>(chipY) * chipSize_;
}

bool MapChip2D::HasPlayerSpawn() const {
    int x, y;
    return GetPlayerSpawnChipPosition(x, y);
}

bool MapChip2D::GetPlayerSpawnChipPosition(int& outX, int& outY) const {
    for (int y = 0; y < mapHeight_; ++y) {
        for (int x = 0; x < mapWidth_; ++x) {
            if (mapData_[y][x] == ChipType::kPlayerSpawn) {
                outX = x;
                outY = y;
                return true;
            }
        }
    }
    return false;
}

Vector3 MapChip2D::GetPlayerSpawnWorldPosition(const Vector3& defaultPos) const {
    int x, y;
    if (GetPlayerSpawnChipPosition(x, y)) {
        return Vector3{
            ChipToWorldX(x) + chipSize_ * 0.5f,
            ChipToWorldY(y) + chipSize_ * 0.5f,
            0.0f
        };
    }
    return defaultPos;
}

std::vector<PrimitiveObject*> MapChip2D::GetPrimitiveObjects() {
    // 互換性のため空を返すか、必要な場合は GameObject から収集する
    std::vector<PrimitiveObject*> list;
    return list;
}

void MapChip2D::BuildMap() {
    // 横30 x 縦15 のシンプルなステージ
    // 下が y=0, 上が y=14
    // 1 = ブロック, 0 = 空気
    mapWidth_ = 40;
    mapHeight_ = 15;

    // まず全部空気で初期化
    mapData_.resize(mapHeight_, std::vector<ChipType>(mapWidth_, ChipType::kNone));

    // --- 地面（y=0）を敷く ---
    for (int x = 0; x < mapWidth_; ++x) {
        mapData_[0][x] = ChipType::kBlock;
    }

    // --- y=1にも地面（厚みを持たせる） ---
    for (int x = 0; x < mapWidth_; ++x) {
        mapData_[1][x] = ChipType::kBlock;
    }

    // --- 左壁 ---
    for (int y = 0; y < mapHeight_; ++y) {
        mapData_[y][0] = ChipType::kBlock;
    }

    // --- 右壁 ---
    for (int y = 0; y < mapHeight_; ++y) {
        mapData_[y][mapWidth_ - 1] = ChipType::kBlock;
    }

    // --- 穴を作る（代わりにデスブロックを設置）---
    mapData_[0][8] = ChipType::kDeathBlock;
    mapData_[1][8] = ChipType::kDeathBlock;
    mapData_[0][9] = ChipType::kDeathBlock;
    mapData_[1][9] = ChipType::kDeathBlock;

    // --- 段差（x=12〜14, y=2〜3）---
    for (int x = 12; x <= 14; ++x) {
        mapData_[2][x] = ChipType::kBlock;
        mapData_[3][x] = ChipType::kBlock;
    }

    // --- 浮島（x=18〜22, y=4）---
    for (int x = 18; x <= 22; ++x) {
        mapData_[4][x] = ChipType::kBlock;
    }

    // --- 階段（x=25〜29）---
    for (int step = 0; step < 5; ++step) {
        int x = 25 + step;
        for (int y = 2; y <= 2 + step; ++y) {
            if (x < mapWidth_) {
                mapData_[y][x] = ChipType::kBlock;
            }
        }
    }

    // --- 高い足場（x=32〜36, y=7）---
    for (int x = 32; x <= 36; ++x) {
        mapData_[7][x] = ChipType::kBlock;
    }

    // --- 中間足場（x=15〜17, y=6）---
    for (int x = 15; x <= 17; ++x) {
        mapData_[6][x] = ChipType::kBlock;
    }

    // --- 地面の上にデスブロックを1つ追加 ---
    mapData_[2][20] = ChipType::kDeathBlock;

    // --- ゴール配置 ---
    mapData_[8][35] = ChipType::kGoal;

    // --- コイン配置 ---
    mapData_[4][13] = ChipType::kCoin;
    mapData_[5][20] = ChipType::kCoin;
    mapData_[4][27] = ChipType::kCoin;
}

void MapChip2D::CreateChipObjects() {
    RebuildChipObjects();
}

void MapChip2D::SetChip(int x, int y, ChipType type) {
    if (x < 0 || x >= mapWidth_ || y < 0 || y >= mapHeight_) return;

    // もしプレイヤー初期位置を置こうとしているなら、他の初期位置を消す
    if (type == ChipType::kPlayerSpawn) {
        for (int cy = 0; cy < mapHeight_; ++cy) {
            for (int cx = 0; cx < mapWidth_; ++cx) {
                if (mapData_[cy][cx] == ChipType::kPlayerSpawn) {
                    mapData_[cy][cx] = ChipType::kNone;
                }
            }
        }
    }
    if (mapData_[y][x] != type) {
        mapData_[y][x] = type;
        isDirty_ = true;
    }
}

MapChip2D::ChipType MapChip2D::GetChip(int x, int y) const {
    if (x < 0 || x >= mapWidth_ || y < 0 || y >= mapHeight_) return ChipType::kNone;
    return mapData_[y][x];
}

void MapChip2D::BucketFill(int startX, int startY, ChipType targetType, ChipType replacementType) {
    if (startX < 0 || startX >= mapWidth_ || startY < 0 || startY >= mapHeight_) return;
    if (targetType == replacementType) return;
    if (mapData_[startY][startX] != targetType) return;

    std::vector<std::pair<int, int>> queue;
    queue.push_back({startX, startY});

    while (!queue.empty()) {
        auto [x, y] = queue.back();
        queue.pop_back();

        if (x < 0 || x >= mapWidth_ || y < 0 || y >= mapHeight_) continue;
        if (mapData_[y][x] == targetType) {
            SetChip(x, y, replacementType);
            queue.push_back({x + 1, y});
            queue.push_back({x - 1, y});
            queue.push_back({x, y + 1});
            queue.push_back({x, y - 1});
        }
    }
}

void MapChip2D::ClearMap() {
    for (int y = 0; y < mapHeight_; ++y) {
        for (int x = 0; x < mapWidth_; ++x) {
            mapData_[y][x] = ChipType::kNone;
        }
    }
    RebuildChipObjects();
}

void MapChip2D::ResetMap() {
    if (!currentFilePath_.empty()) {
        LoadFromFile(currentFilePath_);
    } else {
        BuildMap();
        RebuildChipObjects();
    }
}

bool MapChip2D::IsTopBlockCell(int x, int y, ChipType type) const {
    if (y + 1 >= mapHeight_) {
        return true;
    }
    return mapData_[y + 1][x] != type;
}

void MapChip2D::RebuildChipObjects() {
    if (!isRebuildEnabled_) return;

    activeBlocks_.clear();
    activeBlocks_.resize(mapHeight_, std::vector<std::shared_ptr<BaseMapObject>>(mapWidth_, nullptr));
    updateBlocks_.clear();
    coinBlocks_.clear();

    std::vector<std::vector<bool>> visited(mapHeight_, std::vector<bool>(mapWidth_, false));

    Primitive* boxPrimitive = PrimitiveManager::GetInstance()->GetPrimitive(PrimitiveType::Box, 1.0f);

    for (int y = 0; y < mapHeight_; ++y) {
        for (int x = 0; x < mapWidth_; ++x) {
            if (visited[y][x]) continue;

            ChipType type = mapData_[y][x];
            if (type == ChipType::kNone || type == ChipType::kPlayerSpawn || type == ChipType::kRoomRespawn) {
                visited[y][x] = true;
                continue;
            }

            int spanWidth = 1;
            int spanHeight = 1;
            int typeId = static_cast<int>(type);
            
            const CustomBlockDef* def = nullptr;
            if (typeId >= 100) {
                for (const auto& d : customPalette_) {
                    if (d.id == typeId) { def = &d; break; }
                }
            } else {
                for (const auto& d : templatePalette_) {
                    if (d.id == typeId) { def = &d; break; }
                }
            }

            bool canMerge = false;
            if (def) {
                canMerge = (def->type == "NormalBlock" || def->type == "DeathBlock" || def->type == "OneWayBlock" || def->type == "LiftBlock" || def->type == "FallBlock");
                // モデルが設定されている場合や、モヤシェーダー（8近傍の接続判定を使う場合）はマージを無効化する
                if (!def->modelName.empty() || def->shaderMode == kShaderDustMiasma || def->type == "DustBlock") {
                    canMerge = false;
                }
            } else {
                canMerge = (type == ChipType::kBlock || type == ChipType::kDeathBlock || type == ChipType::kOneWayBlock || type == ChipType::kLift);
            }

            if (canMerge) {
                bool useTopTex = (def && !def->topTextureName.empty() && def->modelName.empty());
                bool baseIsTop = useTopTex ? IsTopBlockCell(x, y, type) : false;

                // 水平方向のスパンを探索
                while (x + spanWidth < mapWidth_ && mapData_[y][x + spanWidth] == type && !visited[y][x + spanWidth] &&
                       (!useTopTex || IsTopBlockCell(x + spanWidth, y, type) == baseIsTop)) {
                    spanWidth++;
                }

                // 垂直方向のスパンを探索
                bool canExpandUp = true;
                while (y + spanHeight < mapHeight_ && canExpandUp) {
                    // 追加する行が全て同じ種類で未訪問かチェック
                    for (int w = 0; w < spanWidth; ++w) {
                        if (mapData_[y + spanHeight][x + w] != type || visited[y + spanHeight][x + w] ||
                            (useTopTex && IsTopBlockCell(x + w, y + spanHeight, type) != baseIsTop)) {
                            canExpandUp = false;
                            break;
                        }
                    }
                    if (canExpandUp) {
                        spanHeight++;
                    }
                }
            }

            std::shared_ptr<BaseMapObject> newBlock = InstantiateBlock(x, y, type, spanWidth, spanHeight, boxPrimitive);
            if (newBlock) {
                updateBlocks_.push_back(newBlock);
                if (auto* coin = dynamic_cast<CoinBlock*>(newBlock.get())) {
                    coinBlocks_.push_back(coin);
                }

                for (int h = 0; h < spanHeight; ++h) {
                    for (int w = 0; w < spanWidth; ++w) {
                        activeBlocks_[y + h][x + w] = newBlock;
                        visited[y + h][x + w] = true;
                    }
                }
            } else {
                visited[y][x] = true;
            }

            x += spanWidth - 1;
        }
    }

    // 隣接する FallBlock 同士を相互接続（マップチップ上でくっついていたら連動して落下するようにつなげる）
    for (int y = 0; y < mapHeight_; ++y) {
        for (int x = 0; x < mapWidth_; ++x) {
            auto block = activeBlocks_[y][x];
            if (!block) continue;
            auto* fallBlock = dynamic_cast<FallBlock*>(block.get());
            if (!fallBlock) continue;

            // 上下左右の4近傍をチェック
            const int dx[4] = { 1, -1, 0, 0 };
            const int dy[4] = { 0, 0, 1, -1 };
            for (int i = 0; i < 4; ++i) {
                int nx = x + dx[i];
                int ny = y + dy[i];
                if (nx >= 0 && nx < mapWidth_ && ny >= 0 && ny < mapHeight_) {
                    auto neighbor = activeBlocks_[ny][nx];
                    if (neighbor && neighbor != block) {
                        auto* neighborFall = dynamic_cast<FallBlock*>(neighbor.get());
                        if (neighborFall) {
                            fallBlock->AddConnectedBlock(neighborFall);
                            neighborFall->AddConnectedBlock(fallBlock);
                        }
                    }
                }
            }
        }
    }

    CreateBoundaries();
}

void MapChip2D::CreateBoundaries() {
    for (int i = 0; i < 4; ++i) {
        if (!boundaries_[i]) {
            boundaries_[i] = std::make_unique<GameObject>("Boundary" + std::to_string(i));
            boundaries_[i]->AddComponent<TransformComponent>();
            auto* cc = boundaries_[i]->AddComponent<BoxColliderComponent>();
            cc->SetLayerMask(kLayerBlock);
            cc->SetIsSolid(true);
        }
    }
    
    float w = mapWidth_ * chipSize_;
    float h = mapHeight_ * chipSize_;
    float thickness = 100.0f; // トンネル防止用

    // Bottom
    auto* tc0 = boundaries_[0]->GetComponent<TransformComponent>();
    tc0->SetPosition({w * 0.5f, -thickness * 0.5f, 0.0f});
    tc0->SetScale({w + thickness * 2, thickness, 1.0f});
    boundaries_[0]->GetComponent<BoxColliderComponent>()->SetBoxSize({1.0f, 1.0f, 1.0f});

    // Top
    auto* tc1 = boundaries_[1]->GetComponent<TransformComponent>();
    tc1->SetPosition({w * 0.5f, h + thickness * 0.5f, 0.0f});
    tc1->SetScale({w + thickness * 2, thickness, 1.0f});
    boundaries_[1]->GetComponent<BoxColliderComponent>()->SetBoxSize({1.0f, 1.0f, 1.0f});

    // Left
    auto* tc2 = boundaries_[2]->GetComponent<TransformComponent>();
    tc2->SetPosition({-thickness * 0.5f, h * 0.5f, 0.0f});
    tc2->SetScale({thickness, h, 1.0f});
    boundaries_[2]->GetComponent<BoxColliderComponent>()->SetBoxSize({1.0f, 1.0f, 1.0f});

    // Right
    auto* tc3 = boundaries_[3]->GetComponent<TransformComponent>();
    tc3->SetPosition({w + thickness * 0.5f, h * 0.5f, 0.0f});
    tc3->SetScale({thickness, h, 1.0f});
    boundaries_[3]->GetComponent<BoxColliderComponent>()->SetBoxSize({1.0f, 1.0f, 1.0f});
}

bool MapChip2D::SaveToFile(const std::string& filepath) {
    std::filesystem::path path(filepath);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }

    std::ofstream ofs(filepath);
    if (!ofs.is_open()) return false;

    // JSON文字列として保存
    std::string data = GetMapDataAsString();
    ofs << data;
    ofs.close();

    // 境界線メタデータの保存
    std::string boundsPath = filepath;
    size_t extPos = boundsPath.find_last_of('.');
    if (extPos != std::string::npos) {
        boundsPath = boundsPath.substr(0, extPos) + "_bounds.txt";
    }
    SaveRoomsToFile(boundsPath);

    SaveInitialMapState();
    return true;
}

bool MapChip2D::LoadFromStageName(const std::string& stageName) {
    std::string name = stageName;
    bool hasExt = false;
    if (name.length() >= 4) {
        std::string ext = name.substr(name.length() - 4);
        if (ext == ".txt" || ext == ".TXT") hasExt = true;
    }
    if (!hasExt) name += ".txt";
    std::string filepath = "resources/json/shared/MapData/" + name;
    return LoadFromFile(filepath);
}

bool MapChip2D::LoadFromFile(const std::string& filepath) {
    std::ifstream ifs(filepath);
    if (!ifs.is_open()) return false;

    std::stringstream buffer;
    buffer << ifs.rdbuf();
    bool result = LoadFromString(buffer.str());

    if (result) {
        savedCoinPositions_.clear();
        currentFilePath_ = filepath;
        // 境界線メタデータの読み込み
        std::string boundsPath = filepath;
        size_t lastDot = boundsPath.find_last_of(".");
        if (lastDot != std::string::npos) {
            boundsPath = boundsPath.substr(0, lastDot) + "_bounds.txt";
        } else {
            boundsPath += "_bounds.txt";
        }
        
        if (!LoadRoomsFromFile(boundsPath)) {
            // ファイルがなければデフォルトを生成
            GenerateDefaultRooms();
        }
    }
    
    return result;
}

std::string MapChip2D::GetMapDataAsString() const {
    nlohmann::json j;
    j["mapWidth"] = mapWidth_;
    j["mapHeight"] = mapHeight_;
    
    std::vector<std::vector<int>> terrain(mapHeight_, std::vector<int>(mapWidth_, 0));
    for (int y = 0; y < mapHeight_; ++y) {
        for (int x = 0; x < mapWidth_; ++x) {
            terrain[y][x] = static_cast<int>(mapData_[y][x]);
        }
    }
    j["terrain"] = terrain;
    
    nlohmann::json paletteArray = nlohmann::json::array();
    for (const auto& def : customPalette_) {
        nlohmann::json p;
        p["id"] = def.id;
        p["name"] = def.name;
        p["type"] = def.type;
        p["color"] = {{"r", def.color.x}, {"g", def.color.y}, {"b", def.color.z}, {"a", def.color.w}};
        p["scale"] = {{"x", def.scale.x}, {"y", def.scale.y}, {"z", def.scale.z}};
        p["modelName"] = def.modelName;
        p["textureName"] = def.textureName;
        p["topTextureName"] = def.topTextureName;
        p["shaderMode"] = def.shaderMode;
        p["textureMappingMode"] = def.textureMappingMode;
        p["properties"] = def.properties;
        paletteArray.push_back(p);
    }
    j["customPalette"] = paletteArray;
    
    return j.dump();
}

bool MapChip2D::LoadFromString(const std::string& data) {
    if (data.empty()) return false;
    
    try {
        nlohmann::json j = nlohmann::json::parse(data);
        if (j.contains("mapWidth") && j.contains("mapHeight")) {
            mapWidth_ = j["mapWidth"];
            mapHeight_ = j["mapHeight"];
        }
        
        mapData_.assign(mapHeight_, std::vector<ChipType>(mapWidth_, ChipType::kNone));
        if (j.contains("terrain")) {
            auto terrain = j["terrain"];
            for (int y = 0; y < mapHeight_ && y < terrain.size(); ++y) {
                auto row = terrain[y];
                for (int x = 0; x < mapWidth_ && x < row.size(); ++x) {
                    mapData_[y][x] = static_cast<ChipType>(row[x].get<int>());
                }
            }
        }
        
        // customPalette_ はクリアせず統合する
        if (j.contains("customPalette")) {
            auto paletteArray = j["customPalette"];
            for (const auto& p : paletteArray) {
                CustomBlockDef def;
                if (p.contains("id")) def.id = p["id"];
                if (p.contains("name")) def.name = p["name"];
                if (p.contains("type")) def.type = p["type"];
                if (p.contains("color")) {
                    def.color.x = p["color"]["r"];
                    def.color.y = p["color"]["g"];
                    def.color.z = p["color"]["b"];
                    def.color.w = p["color"]["a"];
                }
                if (p.contains("scale")) {
                    def.scale.x = p["scale"]["x"];
                    def.scale.y = p["scale"]["y"];
                    def.scale.z = p["scale"]["z"];
                }
                if (p.contains("modelName")) def.modelName = p["modelName"];
                if (p.contains("textureName")) def.textureName = p["textureName"];
                if (p.contains("topTextureName")) def.topTextureName = p["topTextureName"];
                if (p.contains("shaderMode")) def.shaderMode = p["shaderMode"];
                if (p.contains("textureMappingMode")) def.textureMappingMode = p["textureMappingMode"];
                if (p.contains("properties")) def.properties = p["properties"];
                if (def.type == "LiftBlock" && !def.properties.contains("inertiaTime")) {
                    def.properties["inertiaTime"] = 0.5f;
                }
                
                bool found = false;
                for (auto& existing : customPalette_) {
                    if (existing.id == def.id) {
                        existing = def;
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    customPalette_.push_back(def);
                }
            }
            
            // 読み込んだ Custom Block のプロパティ構造をテンプレート（Basic）に合わせる
            for (auto& def : customPalette_) {
                for (const auto& t : templatePalette_) {
                    if (t.type == def.type) {
                        // テンプレートに存在しない古いプロパティは削除する
                        std::vector<std::string> keysToRemove;
                        for (auto& [key, val] : def.properties.items()) {
                            if (!t.properties.contains(key)) {
                                keysToRemove.push_back(key);
                            }
                        }
                        for (const auto& key : keysToRemove) {
                            def.properties.erase(key);
                        }
                        
                        // テンプレートに存在するが Custom Block に無いプロパティは追加する
                        for (auto& [key, val] : t.properties.items()) {
                            if (!def.properties.contains(key)) {
                                def.properties[key] = val;
                            }
                        }
                        break;
                    }
                }
            }
        }
        
        RebuildChipObjects();
        SaveInitialMapState();
        return true;
    } catch (const nlohmann::json::parse_error&) {
        // フォールバック（古いテキスト形式の読み込み）
        std::stringstream iss(data);
        int w, h;
        if (!(iss >> w >> h)) return false;
        if (w < 1 || h < 1) return false;

        mapWidth_ = w;
        mapHeight_ = h;
        mapData_.assign(mapHeight_, std::vector<ChipType>(mapWidth_, ChipType::kNone));

        for (int y = 0; y < mapHeight_; ++y) {
            for (int x = 0; x < mapWidth_; ++x) {
                int val;
                if (iss >> val) {
                    mapData_[y][x] = static_cast<ChipType>(val);
                }
            }
        }
        // 古い形式のテキスト読み込みでも customPalette_ はクリアしない
        RebuildChipObjects();
        SaveInitialMapState();
        return true;
    }
}

void MapChip2D::Resize(int newWidth, int newHeight) {
    if (newWidth <= 0 || newHeight <= 0) return;

    // 現在のデータを退避させつつ新しいグリッドを生成する
    std::vector<std::vector<ChipType>> newMapData(newHeight, std::vector<ChipType>(newWidth, ChipType::kNone));

    // コピー可能な共通範囲を計算
    int copyHeight = (std::min)(mapHeight_, newHeight);
    int copyWidth = (std::min)(mapWidth_, newWidth);

    // 既存データをコピーする
    for (int y = 0; y < copyHeight; ++y) {
        for (int x = 0; x < copyWidth; ++x) {
            newMapData[y][x] = mapData_[y][x];
        }
    }

    mapData_ = std::move(newMapData);
    mapWidth_ = newWidth;
    mapHeight_ = newHeight;

    // 描画オブジェクトを再構築
    RebuildChipObjects();
}

void MapChip2D::GenerateDefaultRooms() {
    rooms_.clear();
    float totalWidth = mapWidth_ * chipSize_;
    float totalHeight = mapHeight_ * chipSize_;
    
    StageRoom room;
    room.x = 0.0f;
    room.y = 0.0f;
    room.width = totalWidth;
    room.height = totalHeight;
    rooms_.push_back(room);
}

bool MapChip2D::SaveRoomsToFile(const std::string& filepath) {
    std::ofstream ofs(filepath);
    if (!ofs.is_open()) return false;

    ofs << rooms_.size() << "\n";
    for (const auto& r : rooms_) {
        ofs << r.x << " " << r.y << " " << r.width << " " << r.height << "\n";
    }
    ofs.close();
    return true;
}

bool MapChip2D::LoadRoomsFromFile(const std::string& filepath) {
    std::ifstream ifs(filepath);
    if (!ifs.is_open()) return false;

    size_t size = 0;
    if (!(ifs >> size)) return false;

    rooms_.clear();
    for (size_t i = 0; i < size; ++i) {
        StageRoom r;
        if (ifs >> r.x >> r.y >> r.width >> r.height) {
            rooms_.push_back(r);
        }
    }
    ifs.close();
    return true;
}

bool MapChip2D::SaveTemplatesToFile(const std::string& filepath) {
    std::filesystem::path path(filepath);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }
    
    nlohmann::json j;
    auto templatesArray = nlohmann::json::array();
    for (const auto& def : templatePalette_) {
        nlohmann::json p;
        p["id"] = def.id;
        p["name"] = def.name;
        p["type"] = def.type;
        p["color"] = {{"r", def.color.x}, {"g", def.color.y}, {"b", def.color.z}, {"a", def.color.w}};
        p["scale"] = {{"x", def.scale.x}, {"y", def.scale.y}, {"z", def.scale.z}};
        p["modelName"] = def.modelName;
        p["textureName"] = def.textureName;
        p["topTextureName"] = def.topTextureName;
        p["shaderMode"] = def.shaderMode;
        p["textureMappingMode"] = def.textureMappingMode;
        p["properties"] = def.properties;
        templatesArray.push_back(p);
    }
    j["templates"] = templatesArray;

    std::ofstream ofs(filepath);
    if (!ofs.is_open()) return false;
    ofs << j.dump(4);
    ofs.close();
    return true;
}

bool MapChip2D::LoadTemplatesFromFile(const std::string& filepath) {
    std::ifstream ifs(filepath);
    if (!ifs.is_open()) return false;

    try {
        nlohmann::json j;
        ifs >> j;
        
        templatePalette_.clear();
        if (j.contains("templates")) {
            auto paletteArray = j["templates"];
            for (const auto& p : paletteArray) {
                CustomBlockDef def;
                if (p.contains("id")) def.id = p["id"];
                if (p.contains("name")) def.name = p["name"];
                if (p.contains("type")) def.type = p["type"];
                if (p.contains("color")) {
                    def.color.x = p["color"]["r"];
                    def.color.y = p["color"]["g"];
                    def.color.z = p["color"]["b"];
                    def.color.w = p["color"]["a"];
                }
                if (p.contains("scale")) {
                    def.scale.x = p["scale"]["x"];
                    def.scale.y = p["scale"]["y"];
                    def.scale.z = p["scale"]["z"];
                }
                if (p.contains("modelName")) def.modelName = p["modelName"];
                if (p.contains("textureName")) def.textureName = p["textureName"];
                if (p.contains("topTextureName")) def.topTextureName = p["topTextureName"];
                if (p.contains("shaderMode")) def.shaderMode = p["shaderMode"];
                if (p.contains("textureMappingMode")) def.textureMappingMode = p["textureMappingMode"];
                if (p.contains("properties")) def.properties = p["properties"];
                if (def.type == "LiftBlock" && !def.properties.contains("inertiaTime")) {
                    def.properties["inertiaTime"] = 0.5f;
                }
                templatePalette_.push_back(def);
            }
        }
        SaveInitialMapState();
        return true;
    } catch (...) {
        return false;
    }
}


std::shared_ptr<BaseMapObject> MapChip2D::InstantiateBlock(int x, int y, ChipType type, int spanWidth, int spanHeight, Primitive* boxPrimitive) {
    float worldX = ChipToWorldX(x) + (spanWidth * chipSize_) * 0.5f;
    float worldY = ChipToWorldY(y) + (spanHeight * chipSize_) * 0.5f;

    std::shared_ptr<BaseMapObject> newBlock = nullptr;
    int typeId = static_cast<int>(type);

    if (type == ChipType::kBlock) {
        newBlock = std::make_shared<NormalBlock>(this, x, y);
    } else if (type == ChipType::kDeathBlock) {
        newBlock = std::make_shared<DeathBlock>(this, x, y);
    } else if (type == ChipType::kGoal) {
        newBlock = std::make_shared<GoalBlock>(this, x, y);
    } else if (type == ChipType::kCoin) {
        newBlock = std::make_shared<CoinBlock>(this, x, y);
    } else if (type == ChipType::kOneWayBlock) {
        newBlock = std::make_shared<OneWayBlock>(this, x, y);
    } else if (type == ChipType::kLift) {
        newBlock = std::make_shared<LiftBlock>(this, x, y);
    } else if (type == ChipType::kRail) {
        newBlock = std::make_shared<RailBlock>(this, x, y);
    } else if (type == ChipType::kJumpBlock) {
        newBlock = std::make_shared<JumpBlock>(this, x, y);
    } else if (type == ChipType::kEnemy) {
        newBlock = std::make_shared<PatrolEnemyBlock>(this, x, y);
    } else if (type == ChipType::kBreakableBlock || typeId == 13) {
        newBlock = std::make_shared<BreakableBlock>(this, x, y);
    } else if (type == ChipType::kDashRecovery || typeId == 14) {
        newBlock = std::make_shared<DashRecovery>(this, x, y);
    } else if (typeId >= 100) {
        const CustomBlockDef* def = nullptr;
        for (const auto& d : customPalette_) {
            if (d.id == typeId) { def = &d; break; }
        }
        if (def) {
            if (def->type == "NormalBlock") newBlock = std::make_shared<NormalBlock>(this, x, y);
            else if (def->type == "DeathBlock") newBlock = std::make_shared<DeathBlock>(this, x, y);
            else if (def->type == "GoalBlock") newBlock = std::make_shared<GoalBlock>(this, x, y);
            else if (def->type == "CoinBlock") newBlock = std::make_shared<CoinBlock>(this, x, y);
            else if (def->type == "OneWayBlock") newBlock = std::make_shared<OneWayBlock>(this, x, y);
            else if (def->type == "LiftBlock") newBlock = std::make_shared<LiftBlock>(this, x, y);
            else if (def->type == "RailBlock") newBlock = std::make_shared<RailBlock>(this, x, y);
            else if (def->type == "JumpBlock") newBlock = std::make_shared<JumpBlock>(this, x, y);
            else if (def->type == "PatrolEnemyBlock") newBlock = std::make_shared<PatrolEnemyBlock>(this, x, y);
            else if (def->type == "BreakableBlock") newBlock = std::make_shared<BreakableBlock>(this, x, y);
            else if (def->type == "DashRecovery") newBlock = std::make_shared<DashRecovery>(this, x, y);
            else if (def->type == "FallBlock") newBlock = std::make_shared<FallBlock>(this, x, y);
            else if (BlockFactory::GetInstance().HasType(def->type)) {
                newBlock = BlockFactory::GetInstance().Create(def->type, this, x, y);
            }
        }
    } else {
        // templatePalette_ に登録されているカスタムタイプ（BlockFactory対応）
        const CustomBlockDef* def = nullptr;
        for (const auto& d : templatePalette_) {
            if (d.id == typeId) { def = &d; break; }
        }
        if (def) {
            if (def->type == "BreakableBlock") {
                newBlock = std::make_shared<BreakableBlock>(this, x, y);
            } else if (def->type == "DashRecovery") {
                newBlock = std::make_shared<DashRecovery>(this, x, y);
            } else if (def->type == "FallBlock") {
                newBlock = std::make_shared<FallBlock>(this, x, y);
            } else if (BlockFactory::GetInstance().HasType(def->type)) {
                newBlock = BlockFactory::GetInstance().Create(def->type, this, x, y);
            }
        }
    }

    if (newBlock) {
        newBlock->Initialize(device_.Get(), boxPrimitive, worldX, worldY, spanWidth * chipSize_, spanHeight * chipSize_);
        
        const CustomBlockDef* def = nullptr;
        if (typeId >= 100) {
            for (const auto& d : customPalette_) {
                if (d.id == typeId) { def = &d; break; }
            }
        } else {
            for (const auto& d : templatePalette_) {
                if (d.id == typeId) { def = &d; break; }
            }
        }
        
        if (def) {
            newBlock->SetProperties(def->properties);
            newBlock->SetBaseColor(def->color);
            if (newBlock->GetGameObject()) {
                if (auto* prc = newBlock->GetGameObject()->GetComponent<PrimitiveRendererComponent>()) {
                    prc->SetColor(def->color);
                    
                    std::string activeTexName = def->textureName;
                    if (!def->topTextureName.empty() && IsTopBlockCell(x, y, type)) {
                        activeTexName = def->topTextureName;
                    }
                    if (!activeTexName.empty()) {
                        std::string fullTex = (activeTexName.find("resources/") == 0) ? activeTexName : ("resources/" + activeTexName);
                        uint32_t handle = TextureManager::GetInstance()->Load(fullTex);
                        prc->SetTextureHandle(TextureManager::GetInstance()->GetGpuHandle(handle));
                    }
                    
                    if (def->shaderMode == kShaderGem) {
                        prc->SetLightingType(2);
                    } else if (def->shaderMode == kShaderDustMiasma) {
                        prc->SetLightingType(3);
                        prc->SetShininess(32.0f);
                        prc->SetEnvironmentCoefficient(1.6f);
                        prc->SetEnableAutoTime(true);
                        prc->SetTimeScale(1.4f);
                        prc->SetIsDoubleSided(false);
                    } else {
                        prc->SetLightingType(1);
                    }
                    

                    if (auto* tc = newBlock->GetGameObject()->GetComponent<TransformComponent>()) {
                        tc->SetScale({ 
                            tc->GetScale().x * def->scale.x, 
                            tc->GetScale().y * def->scale.y, 
                            tc->GetScale().z * def->scale.z 
                        });
                        newBlock->SetBaseScale(tc->GetScale());
                    }
                }
            }
            
            if (!def->modelName.empty()) {
                Model* model = nullptr;
                std::string fullPath = (def->modelName.find("resources/") == 0) ? def->modelName : ("resources/" + def->modelName);
                std::filesystem::path p(fullPath);
                std::string ext = p.extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(::tolower(c)); });

                if (ext == ".obj" || ext == ".gltf" || ext == ".glb") {
                    std::string dirPath = p.parent_path().string();
                    std::string fileName = p.filename().string();
                    std::replace(dirPath.begin(), dirPath.end(), '\\', '/');
                    model = ModelManager::GetInstance()->GetModel(dirPath, fileName);
                } else {
                    model = ModelManager::GetInstance()->GetModel("resources/Object/School/" + def->modelName, def->modelName + ".obj");
                    if (!model) {
                        model = ModelManager::GetInstance()->GetModel("resources/models", def->modelName + ".obj");
                    }
                    if (!model) {
                        model = ModelManager::GetInstance()->GetModel("resources/Object/Original/" + def->modelName, def->modelName + ".gltf");
                    }
                    if (!model) {
                        model = ModelManager::GetInstance()->GetModel("resources/Object/School/" + def->modelName, def->modelName + ".gltf");
                    }
                }
                
                if (model && newBlock->GetGameObject()) {
                    // PrimitiveRendererComponent を無効化する代わりに、MeshRendererComponent を追加
                    auto* mrc = newBlock->GetGameObject()->AddComponent<MeshRendererComponent>();
                    mrc->Initialize(device_.Get(), model);
                    
                    if (!def->textureName.empty()) {
                        std::string fullTex = (def->textureName.find("resources/") == 0) ? def->textureName : ("resources/" + def->textureName);
                        uint32_t handle = TextureManager::GetInstance()->Load(fullTex);
                        mrc->SetTextureHandle(TextureManager::GetInstance()->GetGpuHandle(handle));
                    } else {
                        std::string modelTex = model->GetModelData().material.textureFilePath;
                        if (!modelTex.empty() && std::filesystem::exists(modelTex)) {
                            uint32_t handle = TextureManager::GetInstance()->Load(modelTex);
                            mrc->SetTextureHandle(TextureManager::GetInstance()->GetGpuHandle(handle));
                        } else {
                            mrc->SetTextureHandle(gpuHandle_);
                        }
                    }
                    mrc->SetColor(def->color);
                    newBlock->SetBaseColor(def->color);

                    if (def->shaderMode == kShaderGem) {
                        mrc->SetLightingType(2);
                    } else if (def->shaderMode == kShaderDustMiasma) {
                        mrc->SetLightingType(3);
                        mrc->SetShininess(32.0f);
                        mrc->SetEnvironmentCoefficient(1.6f);
                    } else {
                        mrc->SetLightingType(1);
                    }

                    if (auto* tc = newBlock->GetGameObject()->GetComponent<TransformComponent>()) {
                        tc->SetPosition({ worldX, worldY, 0.0f });
                        tc->SetScale(def->scale);
                        newBlock->SetBaseScale(tc->GetScale());
                    }
                    
                    // モデルがある場合はプリミティブを非表示または削除（コンポーネントを取り除く機能がない場合はアルファ0にする等）
                    if (auto* prc = newBlock->GetGameObject()->GetComponent<PrimitiveRendererComponent>()) {
                        prc->SetAlpha(0.0f); // 透明にして見えなくする
                    }
                }
            }
        }

        if (newBlock->GetGameObject()) {
            newBlock->GetGameObject()->SetName("MapChip_" + std::to_string(x) + "_" + std::to_string(y));
            if (auto* prc = newBlock->GetGameObject()->GetComponent<PrimitiveRendererComponent>()) {
                if (type != ChipType::kEnemy && (def == nullptr || def->type != "PatrolEnemyBlock")) {
                    if (auto* tc = newBlock->GetGameObject()->GetComponent<TransformComponent>()) {
                        float tileX = tc->GetScale().x / chipSize_;
                        float tileY = tc->GetScale().y / chipSize_;
                        float tileZ = tc->GetScale().z / chipSize_;
                        Matrix4x4 uvTrans = TransformFunctions::MakeScaleMatrix({tileX, tileY, tileZ});
                        if (prc->GetMaterial().lightingType == 3) {
                            auto isMiasmaNeighbor = [&](int nx, int ny) -> bool {
                                if (nx < 0 || nx >= mapWidth_ || ny < 0 || ny >= mapHeight_) return false;
                                ChipType nt = mapData_[ny][nx];
                                if (nt == ChipType::kNone) return false;
                                if (nt == type) return true;
                                int nId = static_cast<int>(nt);
                                const CustomBlockDef* nDef = (nId >= 100) ? FindCustomBlockDef(nId) : FindTemplateBlockDef(nId);
                                return (nDef && (nDef->shaderMode == kShaderDustMiasma || nDef->type == "DustBlock"));
                            };
                            auto isSolidNonMiasmaNeighbor = [&](int nx, int ny) -> bool {
                                if (nx < 0 || nx >= mapWidth_ || ny < 0 || ny >= mapHeight_) return false;
                                ChipType nt = mapData_[ny][nx];
                                if (nt == ChipType::kNone || nt == ChipType::kPlayerSpawn || nt == ChipType::kRoomRespawn ||
                                    nt == ChipType::kCoin || nt == ChipType::kGoal || nt == ChipType::kEnemy ||
                                    nt == ChipType::kRail || nt == ChipType::kDashRecovery) return false;
                                if (isMiasmaNeighbor(nx, ny)) return false;
                                int nId = static_cast<int>(nt);
                                const CustomBlockDef* nDef = (nId >= 100) ? FindCustomBlockDef(nId) : FindTemplateBlockDef(nId);
                                if (nDef) {
                                    return (nDef->type == "NormalBlock" || nDef->type == "DeathBlock" || nDef->type == "OneWayBlock" || nDef->type == "BreakableBlock");
                                }
                                return (nt == ChipType::kBlock || nt == ChipType::kDeathBlock || nt == ChipType::kOneWayBlock || nt == ChipType::kBreakableBlock);
                            };
                            int neighborMask = 0;
                            if (isMiasmaNeighbor(x - 1, y))     neighborMask |= 1;
                            if (isMiasmaNeighbor(x + 1, y))     neighborMask |= 2;
                            if (isMiasmaNeighbor(x, y - 1))     neighborMask |= 4;
                            if (isMiasmaNeighbor(x, y + 1))     neighborMask |= 8;
                            if (isMiasmaNeighbor(x - 1, y - 1)) neighborMask |= 16;
                            if (isMiasmaNeighbor(x + 1, y - 1)) neighborMask |= 32;
                            if (isMiasmaNeighbor(x - 1, y + 1)) neighborMask |= 64;
                            if (isMiasmaNeighbor(x + 1, y + 1)) neighborMask |= 128;
                            if (isSolidNonMiasmaNeighbor(x - 1, y)) neighborMask |= 256;
                            if (isSolidNonMiasmaNeighbor(x + 1, y)) neighborMask |= 512;
                            if (isSolidNonMiasmaNeighbor(x, y - 1)) neighborMask |= 1024;
                            if (isSolidNonMiasmaNeighbor(x, y + 1)) neighborMask |= 2048;
                            uvTrans.m[3][1] = static_cast<float>(neighborMask + 256);
                        }
                        if (def && def->textureMappingMode == kMappingSprite) {
                            prc->SetUVTransform(TransformFunctions::MakeIdentity4x4());
                            prc->SetEnableBoxMapping(0.0f);
                        } else if (def && def->textureMappingMode == kMappingCrossNet) {
                            prc->SetUVTransform(uvTrans);
                            prc->SetEnableBoxMapping(3.0f);
                        } else if (def && def->textureMappingMode == kMappingCrossNet4x4) {
                            prc->SetUVTransform(uvTrans);
                            prc->SetEnableBoxMapping(4.0f);
                        } else {
                            prc->SetUVTransform(uvTrans);
                            prc->SetEnableBoxMapping(1.0f);
                        }
                    }
                } else {
                    prc->SetUVTransform(TransformFunctions::MakeIdentity4x4());
                    prc->SetEnableBoxMapping(0.0f);
                }
            }
        }
    }
    return newBlock;
}

void MapChip2D::ResetBlocks() {
    bool needsFullRebuild = false;
    if (!initialMapData_.empty()) {
        if (mapData_.size() != initialMapData_.size() || (mapData_.empty() ? 0 : mapData_[0].size()) != (initialMapData_.empty() ? 0 : initialMapData_[0].size())) {
            needsFullRebuild = true;
        } else {
            for (size_t y = 0; y < mapData_.size(); ++y) {
                for (size_t x = 0; x < mapData_[y].size(); ++x) {
                    if (mapData_[y][x] != initialMapData_[y][x]) {
                        needsFullRebuild = true;
                        break;
                    }
                }
                if (needsFullRebuild) break;
            }
        }
    }
    if (needsFullRebuild) {
        mapData_ = initialMapData_;
        RebuildChipObjects();
        for (auto* coin : coinBlocks_) {
            const Vector3& initPos = coin->GetInitialPosition();
            for (const auto& savedPos : savedCoinPositions_) {
                if (std::abs(initPos.x - savedPos.x) < 0.01f && std::abs(initPos.y - savedPos.y) < 0.01f) {
                    coin->ApplySavedState();
                    break;
                }
            }
        }
        return;
    }
    for (auto& block : updateBlocks_) {
        if (block) {
            block->Reset();
        }
    }
}

void MapChip2D::SaveCollectedCoins() {
    for (auto* coin : coinBlocks_) {
        if (coin->IsCollected()) {
            coin->SaveCollected();
            const Vector3& initPos = coin->GetInitialPosition();
            bool alreadyRecorded = false;
            for (const auto& savedPos : savedCoinPositions_) {
                if (std::abs(initPos.x - savedPos.x) < 0.01f && std::abs(initPos.y - savedPos.y) < 0.01f) {
                    alreadyRecorded = true;
                    break;
                }
            }
            if (!alreadyRecorded) {
                savedCoinPositions_.push_back(initPos);
            }
        }
    }
}

void MapChip2D::ClearSavedCoins() {
    savedCoinPositions_.clear();
    for (auto* coin : coinBlocks_) {
        coin->ClearSavedState();
    }
}

int MapChip2D::GetTotalCoinCount() const {
    return static_cast<int>(coinBlocks_.size());
}

int MapChip2D::GetCollectedCoinCount() const {
    int count = 0;
    for (const auto* coin : coinBlocks_) {
        if (coin->IsCollected()) {
            count++;
        }
    }
    return count;
}

bool MapChip2D::RemoveCustomBlockDef(int id) {
    auto it = std::remove_if(customPalette_.begin(), customPalette_.end(), [id](const CustomBlockDef& d) { return d.id == id; });
    if (it != customPalette_.end()) {
        customPalette_.erase(it, customPalette_.end());
        return true;
    }
    return false;
}

MapChip2D::CustomBlockDef* MapChip2D::FindCustomBlockDef(int id) {
    for (auto& def : customPalette_) {
        if (def.id == id) return &def;
    }
    return nullptr;
}

const MapChip2D::CustomBlockDef* MapChip2D::FindCustomBlockDef(int id) const {
    for (const auto& def : customPalette_) {
        if (def.id == id) return &def;
    }
    return nullptr;
}

bool MapChip2D::RemoveTemplateBlockDef(int id) {
    auto it = std::remove_if(templatePalette_.begin(), templatePalette_.end(), [id](const CustomBlockDef& d) { return d.id == id; });
    if (it != templatePalette_.end()) {
        templatePalette_.erase(it, templatePalette_.end());
        return true;
    }
    return false;
}

MapChip2D::CustomBlockDef* MapChip2D::FindTemplateBlockDef(int id) {
    for (auto& def : templatePalette_) {
        if (def.id == id) return &def;
    }
    return nullptr;
}

const MapChip2D::CustomBlockDef* MapChip2D::FindTemplateBlockDef(int id) const {
    for (const auto& def : templatePalette_) {
        if (def.id == id) return &def;
    }
    return nullptr;
}

