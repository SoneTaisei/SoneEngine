#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <objidl.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

#include "AutoPlayBridge.h"
#include "../MapChip2D.h"
#include "../Blocks/BaseBlock/GoalBlock.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <queue>
#include <nlohmann/json.hpp>

#ifdef USE_IMGUI
#include "../../../externals/imgui/imgui.h"
#endif

namespace {
constexpr float kStateWriteIntervalSec = 0.15f;
constexpr float kCommandPollIntervalSec = 0.10f;

struct FindWindowData {
    DWORD processId = 0;
    HWND hwnd = nullptr;
};

BOOL CALLBACK EnumGameWindowProc(HWND hwnd, LPARAM lParam) {
    auto* data = reinterpret_cast<FindWindowData*>(lParam);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == data->processId && IsWindowVisible(hwnd) && !IsIconic(hwnd)) {
        RECT rc{};
        if (GetClientRect(hwnd, &rc) && (rc.right - rc.left) > 100 && (rc.bottom - rc.top) > 100) {
            data->hwnd = hwnd;
            return FALSE;
        }
    }
    return TRUE;
}

int GetJpegEncoderClsid(CLSID* pClsid) {
    UINT num = 0;
    UINT size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) {
        return -1;
    }
    std::vector<BYTE> buf(size);
    auto* pInfo = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(num, size, pInfo);
    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pInfo[j].MimeType, L"image/jpeg") == 0) {
            *pClsid = pInfo[j].Clsid;
            return static_cast<int>(j);
        }
    }
    return -1;
}
} // namespace

void AutoPlayBridge::EnsurePathsInitialized() {
    if (pathsInitialized_) {
        return;
    }

    // カレントディレクトリから上方向に AI_tools フォルダを探索する
    std::filesystem::path current = std::filesystem::current_path();
    std::filesystem::path aiToolsDir;
    for (int i = 0; i < 4; ++i) {
        std::filesystem::path candidate = current / "AI_tools";
        if (std::filesystem::exists(candidate) && std::filesystem::is_directory(candidate)) {
            aiToolsDir = candidate;
            break;
        }
        if (!current.has_parent_path() || current == current.parent_path()) {
            break;
        }
        current = current.parent_path();
    }

    if (aiToolsDir.empty()) {
        aiToolsDir = std::filesystem::current_path() / "AI_tools";
    }

    std::filesystem::path runtimeDir = aiToolsDir / "runtime";
    std::error_code ec;
    std::filesystem::create_directories(runtimeDir, ec);

    stateFilePath_ = runtimeDir / "game_state.json";
    commandFilePath_ = runtimeDir / "ai_command.json";
    bugLogFilePath_ = runtimeDir / "bug_events.jsonl";
    strategyFilePath_ = runtimeDir / "bot_strategy.json";
    pathsInitialized_ = true;
}

void AutoPlayBridge::Update(const PlayerState& state, const MapChip2D& map, InputState& inOutInput, float deltaTime) {
    if (!isEnabled_) {
        hasPrevFramePos_ = false;
        actionHistory_.clear();
        progressStagnantTimer_ = 0.0f;
        bestRemainingSteps_ = 999999;
        return;
    }

    EnsurePathsInitialized();

    totalRooms_ = static_cast<int>(map.GetRooms().size());
    hasGoalInCurrentRoom_ = HasGoalInRoom(map, state.currentRoomIndex_);
    if (lastRoomIndex_ != state.currentRoomIndex_) {
        lastRoomIndex_ = state.currentRoomIndex_;
        currentRoomExits_ = DetectRoomExits(map, state.currentRoomIndex_);
        actionHistory_.clear();
        areaStuckTimer_ = 0.0f;
        progressStagnantTimer_ = 0.0f;
        bestRemainingSteps_ = 999999;
    } else if (currentRoomExits_.empty() && totalRooms_ > 0) {
        currentRoomExits_ = DetectRoomExits(map, state.currentRoomIndex_);
    }

    if (mode_ == Mode::FastBot) {
        UpdateFastBotInput(state, map, inOutInput, deltaTime);
    } else {
        stateWriteTimer_ += deltaTime;
        if (stateWriteTimer_ >= kStateWriteIntervalSec) {
            stateWriteTimer_ = 0.0f;
            WriteGameState(state, map);
        }

        commandPollTimer_ += deltaTime;
        if (commandPollTimer_ >= kCommandPollIntervalSec) {
            commandPollTimer_ = 0.0f;
            PollAiCommand();
        }

        ApplyCommandToInput(inOutInput, deltaTime);
    }

    // 入力確定後に毎フレーム異常・壁抜け・行動ループをチェック
    CheckAndLogAnomalies(state, map, inOutInput, deltaTime);
}

std::vector<std::string> AutoPlayBridge::DetectRoomExits(const MapChip2D& map, int roomIndex) const {
    std::vector<std::string> exits;
    const auto& rooms = map.GetRooms();
    if (roomIndex < 0 || roomIndex >= static_cast<int>(rooms.size())) {
        return exits;
    }
    const StageRoom& room = rooms[roomIndex];
    const int width = map.GetWidth();
    const int height = map.GetHeight();
    if (width <= 0 || height <= 0) {
        return exits;
    }

    const int minX = std::clamp(map.WorldToChipX(room.x + 0.1f), 0, width - 1);
    const int maxX = std::clamp(map.WorldToChipX(room.x + room.width - 0.1f), 0, width - 1);
    const int minY = std::clamp(map.WorldToChipY(room.y + 0.1f), 0, height - 1);
    const int maxY = std::clamp(map.WorldToChipY(room.y + room.height - 0.1f), 0, height - 1);

    auto isOpen = [&](int x, int y) {
        auto t = map.GetChipType(x, y);
        return t != MapChip2D::ChipType::kBlock &&
               t != MapChip2D::ChipType::kBreakableBlock &&
               t != MapChip2D::ChipType::kDeathBlock;
    };

    // 右端の壁に縦2マス以上の空きがあるか
    bool hasRightExit = false;
    for (int y = minY; y < maxY; ++y) {
        if (isOpen(maxX, y) && isOpen(maxX, y + 1)) {
            hasRightExit = true;
            break;
        }
    }
    if (hasRightExit) exits.push_back("right");

    // 左端の壁に縦2マス以上の空きがあるか
    bool hasLeftExit = false;
    for (int y = minY; y < maxY; ++y) {
        if (isOpen(minX, y) && isOpen(minX, y + 1)) {
            hasLeftExit = true;
            break;
        }
    }
    if (hasLeftExit) exits.push_back("left");

    // 上端の天井に空きがあるか
    bool hasUpExit = false;
    for (int x = minX; x <= maxX; ++x) {
        if (isOpen(x, maxY)) {
            hasUpExit = true;
            break;
        }
    }
    if (hasUpExit) exits.push_back("up");

    // 下端の床に空きがあるか
    bool hasDownExit = false;
    for (int x = minX; x <= maxX; ++x) {
        if (isOpen(x, minY)) {
            hasDownExit = true;
            break;
        }
    }
    if (hasDownExit) exits.push_back("down");

    return exits;
}

bool AutoPlayBridge::HasGoalInRoom(const MapChip2D& map, int roomIndex) const {
    const auto& rooms = map.GetRooms();
    if (roomIndex < 0 || roomIndex >= static_cast<int>(rooms.size())) {
        return false;
    }
    const StageRoom& room = rooms[roomIndex];
    const int width = map.GetWidth();
    const int height = map.GetHeight();
    const float halfChip = map.GetChipSize() * 0.5f;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            bool isGoalChip = (map.GetChipType(x, y) == MapChip2D::ChipType::kGoal);
            if (!isGoalChip) {
                if (auto* block = map.GetBlock(x, y)) {
                    isGoalChip = (dynamic_cast<GoalBlock*>(block) != nullptr);
                }
            }
            if (isGoalChip) {
                float gx = map.ChipToWorldX(x) + halfChip;
                float gy = map.ChipToWorldY(y) + halfChip;
                if (gx >= room.x && gx <= (room.x + room.width) &&
                    gy >= room.y && gy <= (room.y + room.height)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool AutoPlayBridge::FindNearestGoal(const PlayerState& state, const MapChip2D& map, Vector3& outGoalPos) const {
    const int width = map.GetWidth();
    const int height = map.GetHeight();
    const float halfChip = map.GetChipSize() * 0.5f;

    bool found = false;
    float bestDistSq = (std::numeric_limits<float>::max)();

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            bool isGoalChip = (map.GetChipType(x, y) == MapChip2D::ChipType::kGoal);
            if (!isGoalChip) {
                if (auto* block = map.GetBlock(x, y)) {
                    isGoalChip = (dynamic_cast<GoalBlock*>(block) != nullptr);
                }
            }
            if (isGoalChip) {
                float gx = map.ChipToWorldX(x) + halfChip;
                float gy = map.ChipToWorldY(y) + halfChip;
                float dx = gx - state.position_.x;
                float dy = gy - state.position_.y;
                float distSq = dx * dx + dy * dy;
                if (distSq < bestDistSq) {
                    bestDistSq = distSq;
                    outGoalPos = { gx, gy, 0.0f };
                    found = true;
                }
            }
        }
    }
    return found;
}

std::vector<std::string> AutoPlayBridge::BuildLocalMapGrid(const PlayerState& state, const MapChip2D& map) const {
    constexpr int kRadiusX = 7;
    constexpr int kRadiusY = 4;

    const int playerChipX = map.WorldToChipX(state.position_.x);
    const int playerChipY = map.WorldToChipY(state.position_.y);

    std::vector<std::string> rows;
    rows.reserve(kRadiusY * 2 + 1);

    // 上(+Y)から下(-Y)の順に行を構築し、AIが上下関係を直感的に把握できるようにする
    for (int dy = kRadiusY; dy >= -kRadiusY; --dy) {
        std::string row;
        row.reserve(kRadiusX * 2 + 1);
        for (int dx = -kRadiusX; dx <= kRadiusX; ++dx) {
            if (dx == 0 && dy == 0) {
                row.push_back('P');
                continue;
            }
            int cx = playerChipX + dx;
            int cy = playerChipY + dy;
            if (cx < 0 || cx >= map.GetWidth() || cy < 0 || cy >= map.GetHeight()) {
                row.push_back('#');
                continue;
            }

            switch (map.GetChipType(cx, cy)) {
            case MapChip2D::ChipType::kBlock:
            case MapChip2D::ChipType::kBreakableBlock:
                row.push_back('#');
                break;
            case MapChip2D::ChipType::kOneWayBlock:
                row.push_back('-');
                break;
            case MapChip2D::ChipType::kGoal:
                row.push_back('G');
                break;
            case MapChip2D::ChipType::kDeathBlock:
            case MapChip2D::ChipType::kEnemy:
                row.push_back('X');
                break;
            case MapChip2D::ChipType::kJumpBlock:
                row.push_back('J');
                break;
            default:
                row.push_back('.');
                break;
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

void AutoPlayBridge::WriteGameState(const PlayerState& state, const MapChip2D& map) {
    nlohmann::json j;
    auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();

    j["timestampMs"] = nowMs;
    j["position"] = { state.position_.x, state.position_.y };
    j["velocity"] = { state.velocity_.x, state.velocity_.y };
    j["isOnGround"] = state.isOnGround_;
    j["isTouchingWallLeft"] = state.isTouchingWallLeft_;
    j["isTouchingWallRight"] = state.isTouchingWallRight_;
    j["isDashing"] = state.isDashing_;
    j["canDash"] = state.canDash_;
    j["isDead"] = state.isDead_;
    j["isGoal"] = state.isGoal_;
    j["stamina"] = state.stamina_;
    j["facingDirectionX"] = state.facingDirectionX_;
    j["currentRoomIndex"] = state.currentRoomIndex_;
    j["totalRooms"] = totalRooms_;
    j["hasGoalInCurrentRoom"] = hasGoalInCurrentRoom_;
    j["roomExits"] = currentRoomExits_;

    Vector3 goalPos{};
    if (FindNearestGoal(state, map, goalPos)) {
        j["goalPosition"] = { goalPos.x, goalPos.y };
        j["goalDelta"] = { goalPos.x - state.position_.x, goalPos.y - state.position_.y };
    }
    j["localMap"] = BuildLocalMapGrid(state, map);

    std::filesystem::path tempPath = stateFilePath_;
    tempPath += ".tmp";

    std::ofstream ofs(tempPath, std::ios::trunc);
    if (!ofs.is_open()) {
        lastError_ = "Failed to open state temp file";
        return;
    }
    ofs << j.dump(2);
    ofs.close();

    std::error_code ec;
    std::filesystem::rename(tempPath, stateFilePath_, ec);
    if (ec) {
        // Windows環境でrenameが既存ファイルにより失敗する場合のフォールバック
        std::filesystem::copy_file(tempPath, stateFilePath_, std::filesystem::copy_options::overwrite_existing, ec);
        std::filesystem::remove(tempPath, ec);
    }
}

void AutoPlayBridge::PollAiCommand() {
    std::error_code ec;
    if (!std::filesystem::exists(commandFilePath_, ec)) {
        return;
    }

    auto writeTime = std::filesystem::last_write_time(commandFilePath_, ec);
    if (ec) {
        return;
    }
    if (hasLastCommandWriteTime_ && writeTime == lastCommandWriteTime_) {
        return;
    }

    std::ifstream ifs(commandFilePath_);
    if (!ifs.is_open()) {
        return;
    }

    try {
        nlohmann::json j;
        ifs >> j;

        int seq = j.value("seq", activeCommand_.seq + 1);
        float moveX = std::clamp(j.value("moveX", 0.0f), -1.0f, 1.0f);
        float moveY = std::clamp(j.value("moveY", 0.0f), -1.0f, 1.0f);
        bool jump = j.value("jump", false);
        bool dash = j.value("dash", false);
        bool cling = j.value("cling", false);
        int durationMs = std::clamp(j.value("durationMs", 500), 50, 5000);
        std::string reason = j.value("reason", "");

        if (seq != activeCommand_.seq || !hasLastCommandWriteTime_) {
            activeCommand_.seq = seq;
            activeCommand_.moveX = moveX;
            activeCommand_.moveY = moveY;
            activeCommand_.jump = jump;
            activeCommand_.dash = dash;
            activeCommand_.cling = cling;
            activeCommand_.remainingSec = static_cast<float>(durationMs) / 1000.0f;
            activeCommand_.isFirstFrame = true;
            activeCommand_.reason = reason;
        }

        lastCommandWriteTime_ = writeTime;
        hasLastCommandWriteTime_ = true;
        lastError_.clear();
    } catch (const std::exception& e) {
        lastError_ = e.what();
    }
}

void AutoPlayBridge::ApplyCommandToInput(InputState& inOutInput, float deltaTime) {
    InputState autoInput{};

    if (activeCommand_.remainingSec > 0.0f) {
        autoInput.moveX = activeCommand_.moveX;
        autoInput.moveY = activeCommand_.moveY;

        if (activeCommand_.jump) {
            autoInput.isJumpPressed = activeCommand_.isFirstFrame;
            autoInput.isJumpHeld = true;
        }
        if (activeCommand_.dash) {
            autoInput.isDashPressed = activeCommand_.isFirstFrame;
        }
        autoInput.isClingHeld = activeCommand_.cling;

        activeCommand_.isFirstFrame = false;
        activeCommand_.remainingSec -= deltaTime;
        if (activeCommand_.remainingSec <= 0.0f) {
            activeCommand_.remainingSec = 0.0f;
            if (activeCommand_.jump) {
                autoInput.isJumpReleased = true;
            }
        }
    }

    inOutInput = autoInput;
}

bool AutoPlayBridge::ComputePathToGoal(const PlayerState& state, const MapChip2D& map, Vector3& outWaypointPos) {
    const int width = map.GetWidth();
    const int height = map.GetHeight();
    if (width <= 0 || height <= 0) {
        return false;
    }

    const int startX = std::clamp(map.WorldToChipX(state.position_.x), 0, width - 1);
    const int startY = std::clamp(map.WorldToChipY(state.position_.y), 0, height - 1);

    auto isSolidOrDanger = [&](int x, int y) {
        if (x < 0 || x >= width || y < 0 || y >= height) {
            return true;
        }
        auto t = map.GetChipType(x, y);
        return t == MapChip2D::ChipType::kBlock ||
               t == MapChip2D::ChipType::kBreakableBlock ||
               t == MapChip2D::ChipType::kDeathBlock ||
               t == MapChip2D::ChipType::kEnemy;
    };

    // プレイヤーは高さ約1.6マス(halfHeight=0.8)あるため、縦2マス分の空きが必要
    auto isBlocked = [&](int x, int y) {
        return isSolidOrDanger(x, y) || isSolidOrDanger(x, y + 1);
    };

    auto isStandable = [&](int x, int y) {
        if (x < 0 || x >= width || y < 0 || y >= height) {
            return false;
        }
        auto t = map.GetChipType(x, y);
        return t == MapChip2D::ChipType::kBlock ||
               t == MapChip2D::ChipType::kBreakableBlock ||
               t == MapChip2D::ChipType::kOneWayBlock ||
               t == MapChip2D::ChipType::kJumpBlock ||
               t == MapChip2D::ChipType::kLift;
    };

    auto isGoalCell = [&](int x, int y) {
        if (map.GetChipType(x, y) == MapChip2D::ChipType::kGoal) {
            return true;
        }
        if (auto* block = map.GetBlock(x, y)) {
            return dynamic_cast<GoalBlock*>(block) != nullptr;
        }
        return false;
    };

    const int total = width * height;
    const int kInf = (std::numeric_limits<int>::max)() / 4;
    std::vector<int> dist(total, kInf);
    std::vector<int> parent(total, -1);

    using Node = std::pair<int, int>; // (cost, index)
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;

    const int startIdx = startY * width + startX;
    dist[startIdx] = 0;
    pq.push({ 0, startIdx });

    int goalIdx = -1;
    const int dxList[4] = { 1, -1, 0, 0 };
    const int dyList[4] = { 0, 0, 1, -1 };

    while (!pq.empty()) {
        auto [cost, idx] = pq.top();
        pq.pop();

        if (cost > dist[idx]) {
            continue;
        }

        const int cx = idx % width;
        const int cy = idx / width;
        if (isGoalCell(cx, cy)) {
            goalIdx = idx;
            break;
        }

        for (int i = 0; i < 4; ++i) {
            const int nx = cx + dxList[i];
            const int ny = cy + dyList[i];
            if (isBlocked(nx, ny)) {
                continue;
            }

            // 足場のあるマスを優先し、深い谷底や空中移動は高コストにして上の足場から飛び越えるルートを選ぶ
            int stepCost = 4;
            if (isStandable(nx, ny - 1) || map.GetChipType(nx, ny) == MapChip2D::ChipType::kOneWayBlock) {
                stepCost = 1;
            } else if (dyList[i] > 0) {
                stepCost = 2;
            } else if (dyList[i] < 0 && !isStandable(nx, ny - 2)) {
                stepCost = 10;
            }

            const int nIdx = ny * width + nx;
            if (cost + stepCost < dist[nIdx]) {
                dist[nIdx] = cost + stepCost;
                parent[nIdx] = idx;
                pq.push({ dist[nIdx], nIdx });
            }
        }
    }

    if (goalIdx < 0) {
        remainingPathSteps_ = 0;
        return false;
    }

    std::vector<int> path;
    for (int cur = goalIdx; cur != -1; cur = parent[cur]) {
        path.push_back(cur);
    }
    std::reverse(path.begin(), path.end());
    remainingPathSteps_ = static_cast<int>(path.size()) - 1;

    // 現在位置から3〜4マス先の経由点を選ぶ
    size_t lookAhead = (std::min)(path.size() - 1, static_cast<size_t>(4));
    const int targetIdx = path[lookAhead];
    const int tx = targetIdx % width;
    const int ty = targetIdx / width;
    const float halfChip = map.GetChipSize() * 0.5f;
    outWaypointPos = { map.ChipToWorldX(tx) + halfChip, map.ChipToWorldY(ty) + halfChip, 0.0f };
    return true;
}

void AutoPlayBridge::PollBotStrategy() {
    std::error_code ec;
    if (!std::filesystem::exists(strategyFilePath_, ec)) {
        return;
    }
    auto writeTime = std::filesystem::last_write_time(strategyFilePath_, ec);
    if (ec || (hasLastStrategyWriteTime_ && writeTime == lastStrategyWriteTime_)) {
        return;
    }

    std::ifstream ifs(strategyFilePath_);
    if (!ifs.is_open()) {
        return;
    }

    try {
        nlohmann::json j;
        ifs >> j;
        jumpLookAheadBlocks_ = std::clamp(j.value("jumpLookAheadBlocks", 2.0f), 1.0f, 5.0f);
        dashOnHazard_ = j.value("dashOnHazard", true);
        aiAllowCling_ = j.value("allowCling", true);
        float prefDir = std::clamp(j.value("preferredDirX", 0.0f), -1.0f, 1.0f);
        float overrideSec = std::clamp(j.value("overrideSec", 0.0f), 0.0f, 5.0f);
        if (std::abs(prefDir) > 0.1f && overrideSec > 0.0f) {
            aiOverrideDirX_ = (prefDir > 0.0f) ? 1.0f : -1.0f;
            aiOverrideTimer_ = overrideSec;
        }
        strategyNote_ = j.value("note", "");

        if (j.contains("avoidZones") && j["avoidZones"].is_array()) {
            avoidZones_.clear();
            for (const auto& z : j["avoidZones"]) {
                AvoidZone az;
                az.x = z.value("x", 0.0f);
                az.radius = std::clamp(z.value("radius", 2.5f), 0.5f, 8.0f);
                az.useDash = z.value("useDash", true);
                avoidZones_.push_back(az);
            }
        }

        lastStrategyWriteTime_ = writeTime;
        hasLastStrategyWriteTime_ = true;
    } catch (...) {
        // 書き込み途中などで失敗した場合は次回リトライ
    }
}

void AutoPlayBridge::UpdateFastBotInput(const PlayerState& state, const MapChip2D& map, InputState& inOutInput, float deltaTime) {
    InputState botInput{};

    // AIが更新した作戦ファイルを定期的に読み込む
    strategyPollTimer_ -= deltaTime;
    if (strategyPollTimer_ <= 0.0f) {
        strategyPollTimer_ = 0.5f;
        PollBotStrategy();
    }

    // 定期的にゴールまでの経路を再計算
    pathRecalcTimer_ -= deltaTime;
    if (pathRecalcTimer_ <= 0.0f) {
        pathRecalcTimer_ = 0.35f;
        hasPathWaypoint_ = ComputePathToGoal(state, map, currentWaypointPos_);
    }

    // 基本の進行方向を決定（経路探索の経由点 > ゴール直線 > 右方向）
    float targetDirX = botDirX_;
    bool needClimbUp = false;
    if (hasPathWaypoint_) {
        float dx = currentWaypointPos_.x - state.position_.x;
        float dy = currentWaypointPos_.y - state.position_.y;
        if (dx > 0.25f) {
            targetDirX = 1.0f;
        } else if (dx < -0.25f) {
            targetDirX = -1.0f;
        } else {
            targetDirX = (state.facingDirectionX_ >= 0.0f) ? 1.0f : -1.0f;
        }
        needClimbUp = (dy > 0.45f);
    } else {
        // 経路が見つからない場合は部屋の出口方向やゴール方向を優先
        bool hasRight = std::find(currentRoomExits_.begin(), currentRoomExits_.end(), "right") != currentRoomExits_.end();
        bool hasLeft = std::find(currentRoomExits_.begin(), currentRoomExits_.end(), "left") != currentRoomExits_.end();
        bool hasUp = std::find(currentRoomExits_.begin(), currentRoomExits_.end(), "up") != currentRoomExits_.end();

        if (hasRight && !hasLeft) {
            targetDirX = 1.0f;
        } else if (hasLeft && !hasRight) {
            targetDirX = -1.0f;
        } else {
            Vector3 goalPos{};
            if (FindNearestGoal(state, map, goalPos)) {
                float dx = goalPos.x - state.position_.x;
                float dy = goalPos.y - state.position_.y;
                if (std::abs(dx) > 0.3f) {
                    targetDirX = (dx > 0.0f) ? 1.0f : -1.0f;
                }
                needClimbUp = (dy > 0.8f);
            }
        }
        if (hasUp) {
            needClimbUp = true;
        }
    }

    // スタック（同じ場所から動けない）検出と脱出処理
    if (!hasBotLastCheckPos_) {
        botLastCheckPos_ = state.position_;
        hasBotLastCheckPos_ = true;
    }
    float movedDistSq = (state.position_.x - botLastCheckPos_.x) * (state.position_.x - botLastCheckPos_.x) +
                        (state.position_.y - botLastCheckPos_.y) * (state.position_.y - botLastCheckPos_.y);
    if (movedDistSq < 0.02f) {
        botStuckTimer_ += deltaTime;
        if (botStuckTimer_ >= 1.2f) {
            botStuckTimer_ = 0.0f;
            botEscapeTimer_ = 0.55f;
            if (!hasPathWaypoint_) {
                botDirX_ = -botDirX_;
            }
        }
    } else {
        botStuckTimer_ = 0.0f;
        botLastCheckPos_ = state.position_;
    }

    if (aiOverrideTimer_ > 0.0f) {
        aiOverrideTimer_ -= deltaTime;
        targetDirX = aiOverrideDirX_;
    } else if (botEscapeTimer_ > 0.0f) {
        botEscapeTimer_ -= deltaTime;
        targetDirX = -targetDirX;
    }

    botInput.moveX = targetDirX;

    // 前方の地形を1〜2マス先読み
    const int cx = map.WorldToChipX(state.position_.x);
    const int cy = map.WorldToChipY(state.position_.y);
    const int stepX = (targetDirX >= 0.0f) ? 1 : -1;

    auto isHazardOrWall = [&](int x, int y) {
        if (x < 0 || x >= map.GetWidth() || y < 0 || y >= map.GetHeight()) {
            return true;
        }
        auto t = map.GetChipType(x, y);
        return t == MapChip2D::ChipType::kBlock ||
               t == MapChip2D::ChipType::kBreakableBlock ||
               t == MapChip2D::ChipType::kDeathBlock ||
               t == MapChip2D::ChipType::kEnemy;
    };

    int lookAheadMax = static_cast<int>(std::ceil(jumpLookAheadBlocks_));
    bool wallAhead = false;
    bool pitAhead = false;
    for (int i = 1; i <= lookAheadMax; ++i) {
        if (isHazardOrWall(cx + stepX * i, cy) || isHazardOrWall(cx + stepX * i, cy + 1)) {
            wallAhead = true;
        }
        if ((cy - 1 >= 0) && (cx + stepX * i >= 0 && cx + stepX * i < map.GetWidth())) {
            auto below = map.GetChipType(cx + stepX * i, cy - 1);
            if (below == MapChip2D::ChipType::kNone || below == MapChip2D::ChipType::kDeathBlock) {
                pitAhead = true;
            }
        }
    }
    bool touchingTargetWall = (targetDirX > 0.0f && state.isTouchingWallRight_) ||
                              (targetDirX < 0.0f && state.isTouchingWallLeft_);

    // AIが指定した危険ゾーン（左壁際での暴発は防止）
    bool inAvoidZone = false;
    bool avoidZoneDash = false;
    if (!state.isTouchingWallLeft_) {
        for (const auto& az : avoidZones_) {
            if (std::abs(state.position_.x - az.x) <= az.radius) {
                inAvoidZone = true;
                if (az.useDash) {
                    avoidZoneDash = true;
                }
                break;
            }
        }
    }

    // ジャンプ・壁登り・ダッシュ判断
    if (state.isOnGround_ && (wallAhead || pitAhead || touchingTargetWall || needClimbUp || inAvoidZone || botEscapeTimer_ > 0.0f)) {
        botInput.isJumpPressed = true;
        botJumpHoldTimer_ = 0.35f;
    } else if (!state.isOnGround_ && (touchingTargetWall || needClimbUp)) {
        if (touchingTargetWall && aiAllowCling_) {
            botInput.isClingHeld = true;
            botInput.moveY = 1.0f;
        }
        if (state.stamina_ > 15.0f && botJumpHoldTimer_ <= 0.0f && touchingTargetWall && aiAllowCling_) {
            botInput.isJumpPressed = true;
            botJumpHoldTimer_ = 0.25f;
        }
    }

    if (botJumpHoldTimer_ > 0.0f) {
        botJumpHoldTimer_ -= deltaTime;
        botInput.isJumpHeld = true;
    }

    if (!state.isOnGround_ && state.canDash_ &&
        (pitAhead || (dashOnHazard_ && wallAhead) || avoidZoneDash || botEscapeTimer_ > 0.0f)) {
        botInput.isDashPressed = true;
    }

    inOutInput = botInput;
}

void AutoPlayBridge::CheckAndLogAnomalies(const PlayerState& state, const MapChip2D& map, const InputState& currentInput, float deltaTime) {
    if (anomalyCooldownTimer_ > 0.0f) {
        anomalyCooldownTimer_ -= deltaTime;
    }

    // 死亡した瞬間を1回だけイベントとしてAIに通知
    if (state.isDead_ && !wasDeadLastFrame_) {
        AppendBugEvent("PLAYER_DEATH", "プレイヤーが死亡しました（トゲ・敵・落下など）", state, map);
    }
    wasDeadLastFrame_ = state.isDead_;

    // 死亡・リスポーン演出中は座標ワープ誤検知を防ぐためスキップ
    if (state.isDead_ || state.isRespawning_ || state.isGoal_) {
        hasPrevFramePos_ = false;
        anomalyStuckTimer_ = 0.0f;
        areaStuckTimer_ = 0.0f;
        actionHistory_.clear();
        progressStagnantTimer_ = 0.0f;
        bestRemainingSteps_ = 999999;
        return;
    }

    // 1. 座標NaN・マップ範囲外チェック
    if (std::isnan(state.position_.x) || std::isnan(state.position_.y)) {
        if (anomalyCooldownTimer_ <= 0.0f) {
            AppendBugEvent("NAN_POSITION", "プレイヤー座標がNaNになりました", state, map);
            anomalyCooldownTimer_ = 1.5f;
        }
        hasPrevFramePos_ = false;
        return;
    }

    const int cx = map.WorldToChipX(state.position_.x);
    const int cy = map.WorldToChipY(state.position_.y);
    if (cx < 0 || cx >= map.GetWidth() || cy < 0 || cy >= map.GetHeight()) {
        if (anomalyCooldownTimer_ <= 0.0f) {
            AppendBugEvent("OUT_OF_BOUNDS", "マップ範囲外に出ました", state, map);
            anomalyCooldownTimer_ = 1.5f;
        }
        prevFramePos_ = state.position_;
        hasPrevFramePos_ = true;
        return;
    }

    // 2. 壁めり込み（壁抜け）チェック
    auto currentChip = map.GetChipType(cx, cy);
    if (currentChip == MapChip2D::ChipType::kBlock || currentChip == MapChip2D::ChipType::kBreakableBlock) {
        if (anomalyCooldownTimer_ <= 0.0f) {
            AppendBugEvent("WALL_PENETRATION", "プレイヤー中心座標が壁ブロック内部に入り込んでいます", state, map);
            anomalyCooldownTimer_ = 1.5f;
        }
    }

    // 3. 1フレーム高速貫通（トンネリング）チェック
    if (hasPrevFramePos_) {
        float dx = state.position_.x - prevFramePos_.x;
        float dy = state.position_.y - prevFramePos_.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist >= map.GetChipSize() * 0.9f && anomalyCooldownTimer_ <= 0.0f) {
            AppendBugEvent("TUNNELING_OR_WARP", "1フレームの移動量が大きく壁を貫通した疑いがあります", state, map);
            anomalyCooldownTimer_ = 1.5f;
        }

        // 4. 長時間スタックチェック（壁接触中、または同じ狭いエリアに4秒以上滞留）
        if (dist < 0.01f && (state.isTouchingWallLeft_ || state.isTouchingWallRight_)) {
            anomalyStuckTimer_ += deltaTime;
            if (anomalyStuckTimer_ >= 3.0f && anomalyCooldownTimer_ <= 0.0f) {
                AppendBugEvent("STUCK_ON_WALL", "壁に接触したまま3秒以上移動できていません", state, map);
                anomalyCooldownTimer_ = 3.0f;
                anomalyStuckTimer_ = 0.0f;
            }
        } else {
            anomalyStuckTimer_ = 0.0f;
        }

        if (!hasAreaAnchorPos_) {
            areaAnchorPos_ = state.position_;
            hasAreaAnchorPos_ = true;
        }
        float areaDx = state.position_.x - areaAnchorPos_.x;
        float areaDy = state.position_.y - areaAnchorPos_.y;
        if ((areaDx * areaDx + areaDy * areaDy) < 4.0f) { // 半径2m以内
            areaStuckTimer_ += deltaTime;
            if (areaStuckTimer_ >= 4.0f && anomalyCooldownTimer_ <= 0.0f) {
                AppendBugEvent("STUCK_IN_AREA", "同じエリア(半径2m以内)に4秒以上とどまっています", state, map);
                anomalyCooldownTimer_ = 4.0f;
                areaStuckTimer_ = 0.0f;
                botEscapeTimer_ = 0.7f; // 強めに脱出動作を入れる
            }
        } else {
            areaAnchorPos_ = state.position_;
            areaStuckTimer_ = 0.0f;
        }

        // 5. 同じ行動・座標のループ検知 & ゴール進捗停滞検知
        if (hasPathWaypoint_ && remainingPathSteps_ > 0) {
            if (remainingPathSteps_ < bestRemainingSteps_) {
                bestRemainingSteps_ = remainingPathSteps_;
                progressStagnantTimer_ = 0.0f;
            } else {
                progressStagnantTimer_ += deltaTime;
            }
        }

        actionSampleTimer_ += deltaTime;
        if (actionSampleTimer_ >= 0.5f) {
            actionSampleTimer_ = 0.0f;
            int mask = 0;
            if (currentInput.moveX > 0.2f) mask |= 1;
            else if (currentInput.moveX < -0.2f) mask |= 2;
            if (currentInput.isJumpHeld || currentInput.isJumpPressed) mask |= 4;
            if (currentInput.isClingHeld) mask |= 8;
            if (currentInput.isDashPressed) mask |= 16;

            ActionSample sample{ cx, cy, mask };
            int matchCount = 0;
            for (const auto& prev : actionHistory_) {
                if (prev.cx == sample.cx && prev.cy == sample.cy && prev.actionMask == sample.actionMask) {
                    matchCount++;
                }
            }

            actionHistory_.push_back(sample);
            if (actionHistory_.size() > 12) {
                actionHistory_.pop_front();
            }

            bool isRepeatedAction = (actionHistory_.size() >= 6 && matchCount >= 2);
            bool isProgressStagnant = (progressStagnantTimer_ >= 6.0f);
            if ((isRepeatedAction || isProgressStagnant) && anomalyCooldownTimer_ <= 0.0f) {
                std::string loopDetail = isRepeatedAction
                    ? "同じ位置・同じ行動の繰り返し(ループ)を検知しました"
                    : "ゴールまでの距離が6秒以上縮まっていません(ループ停滞)";
                AppendBugEvent("ACTION_LOOP", loopDetail, state, map);
                anomalyCooldownTimer_ = 4.5f;
                actionHistory_.clear();
                progressStagnantTimer_ = 0.0f;
                botEscapeTimer_ = 0.8f;
            }
        }
    }

    prevFramePos_ = state.position_;
    hasPrevFramePos_ = true;
}

bool AutoPlayBridge::SaveWindowScreenshotJpg(const std::filesystem::path& outPath) const {
    FindWindowData findData{ GetCurrentProcessId(), nullptr };
    EnumWindows(EnumGameWindowProc, reinterpret_cast<LPARAM>(&findData));
    if (!findData.hwnd) {
        return false;
    }

    RECT clientRc{};
    if (!GetClientRect(findData.hwnd, &clientRc)) {
        return false;
    }
    POINT topLeft{ clientRc.left, clientRc.top };
    ClientToScreen(findData.hwnd, &topLeft);

    const int srcW = clientRc.right - clientRc.left;
    const int srcH = clientRc.bottom - clientRc.top;
    if (srcW <= 0 || srcH <= 0) {
        return false;
    }

    HDC hScreenDC = GetDC(nullptr);
    HDC hMemDC = CreateCompatibleDC(hScreenDC);
    HBITMAP hBmp = CreateCompatibleBitmap(hScreenDC, srcW, srcH);
    HGDIOBJ hOld = SelectObject(hMemDC, hBmp);
    BitBlt(hMemDC, 0, 0, srcW, srcH, hScreenDC, topLeft.x, topLeft.y, SRCCOPY);
    SelectObject(hMemDC, hOld);

    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) != Gdiplus::Ok) {
        DeleteObject(hBmp);
        DeleteDC(hMemDC);
        ReleaseDC(nullptr, hScreenDC);
        return false;
    }

    bool saved = false;
    {
        Gdiplus::Bitmap srcBmp(hBmp, nullptr);
        int dstW = srcW;
        int dstH = srcH;
        if (srcW > 960) {
            dstW = 960;
            dstH = static_cast<int>(std::round(static_cast<double>(srcH) * (960.0 / srcW)));
        }

        Gdiplus::Bitmap dstBmp(dstW, dstH, PixelFormat24bppRGB);
        Gdiplus::Graphics graphics(&dstBmp);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.DrawImage(&srcBmp, 0, 0, dstW, dstH);

        CLSID jpegClsid{};
        if (GetJpegEncoderClsid(&jpegClsid) >= 0) {
            std::filesystem::path tmpPath = outPath;
            tmpPath += ".tmp";
            if (dstBmp.Save(tmpPath.wstring().c_str(), &jpegClsid, nullptr) == Gdiplus::Ok) {
                std::error_code ec;
                std::filesystem::rename(tmpPath, outPath, ec);
                if (ec) {
                    std::filesystem::copy_file(tmpPath, outPath, std::filesystem::copy_options::overwrite_existing, ec);
                    std::filesystem::remove(tmpPath, ec);
                }
                saved = !ec;
            }
        }
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    DeleteObject(hBmp);
    DeleteDC(hMemDC);
    ReleaseDC(nullptr, hScreenDC);
    return saved;
}

void AutoPlayBridge::AppendBugEvent(const std::string& type, const std::string& detail, const PlayerState& state, const MapChip2D& map) {
    std::filesystem::path screenshotPath = bugLogFilePath_.parent_path() / "last_screenshot.jpg";
    bool hasScreenshot = SaveWindowScreenshotJpg(screenshotPath);

    nlohmann::json j;
    auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    j["timestampMs"] = nowMs;
    j["type"] = type;
    j["detail"] = detail;
    if (hasScreenshot) {
        j["screenshotFile"] = screenshotPath.filename().string();
    }
    j["position"] = { state.position_.x, state.position_.y };
    if (hasPrevFramePos_) {
        j["prevPosition"] = { prevFramePos_.x, prevFramePos_.y };
    }
    j["velocity"] = { state.velocity_.x, state.velocity_.y };
    j["isOnGround"] = state.isOnGround_;
    j["isDashing"] = state.isDashing_;
    j["isTouchingWallLeft"] = state.isTouchingWallLeft_;
    j["isTouchingWallRight"] = state.isTouchingWallRight_;
    j["currentRoomIndex"] = state.currentRoomIndex_;
    j["totalRooms"] = totalRooms_;
    j["hasGoalInCurrentRoom"] = hasGoalInCurrentRoom_;
    j["roomExits"] = currentRoomExits_;
    j["localMap"] = BuildLocalMapGrid(state, map);

    std::ofstream ofs(bugLogFilePath_, std::ios::app);
    if (ofs.is_open()) {
        ofs << j.dump() << "\n";
        ofs.close();
        detectedBugCount_++;
        lastDetectedBug_ = type + ": " + detail;
    }
}

void AutoPlayBridge::DisplayImGui() {
#ifdef USE_IMGUI
    if (ImGui::TreeNode("AI自動操作 (AutoPlayBridge)")) {
        ImGui::Checkbox("AI自動操作を有効にする", &isEnabled_);

        int modeInt = static_cast<int>(mode_);
        if (ImGui::RadioButton("高速ボット (60FPS自動探索)", &modeInt, static_cast<int>(Mode::FastBot))) {
            mode_ = Mode::FastBot;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("外部AI操作 (LLM)", &modeInt, static_cast<int>(Mode::ExternalAI))) {
            mode_ = Mode::ExternalAI;
        }

        if (isEnabled_) {
            EnsurePathsInitialized();
            ImGui::Separator();
            ImGui::Text("検知した異常数: %d", detectedBugCount_);
            ImGui::Text("現在の部屋: %d / 全%d部屋 (この部屋にゴール: %s)",
                        lastRoomIndex_, totalRooms_,
                        hasGoalInCurrentRoom_ ? "あり" : "なし->次の部屋へ");
            if (!currentRoomExits_.empty()) {
                std::string exitsStr;
                for (size_t i = 0; i < currentRoomExits_.size(); ++i) {
                    if (i > 0) exitsStr += ", ";
                    exitsStr += currentRoomExits_[i];
                }
                ImGui::Text("部屋の出口方向: %s", exitsStr.c_str());
            }
            if (mode_ == Mode::FastBot) {
                if (hasPathWaypoint_) {
                    ImGui::Text("経路探索: 有効 (残り %d マス / 目標: %.1f, %.1f)",
                                remainingPathSteps_, currentWaypointPos_.x, currentWaypointPos_.y);
                } else {
                    ImGui::Text("経路探索: ゴール経路なし（自由探索）");
                }
                ImGui::Text("AI作戦: 先読み=%.1fマス / 回避ゾーン=%zu個", jumpLookAheadBlocks_, avoidZones_.size());
                if (!strategyNote_.empty()) {
                    ImGui::TextWrapped("AIの作戦メモ: %s", strategyNote_.c_str());
                }
            }
            if (!lastDetectedBug_.empty()) {
                ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "最新の異常: %s", lastDetectedBug_.c_str());
            }
            if (mode_ == Mode::ExternalAI) {
                ImGui::Text("状態出力先: %s", stateFilePath_.string().c_str());
                ImGui::Text("指示読込元: %s", commandFilePath_.string().c_str());
                ImGui::Text("Seq: %d / 残り時間: %.2fs", activeCommand_.seq, activeCommand_.remainingSec);
                if (!activeCommand_.reason.empty()) {
                    ImGui::TextWrapped("AIの判断理由: %s", activeCommand_.reason.c_str());
                }
            }
            if (!lastError_.empty()) {
                ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "読込エラー: %s", lastError_.c_str());
            }
        }
        ImGui::TreePop();
    }
#endif
}
