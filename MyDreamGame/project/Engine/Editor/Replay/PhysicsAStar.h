#pragma once
#include "Game2D/Player/PlayerConfig.h"
#include <vector>
#include <queue>
#include <unordered_set>
#include <cstdint>

class MapChip2D;

/// <summary>
/// 物理A*探索で使用するマクロアクション（複数フレーム単位の操作パッケージ）
/// </summary>
enum class MacroActionType {
    RunRight = 0,   // 右移動（短）
    RunRightLong,   // 右移動（長）
    RunLeft,        // 左移動（短）
    RunLeftLong,    // 左移動（長）
    JumpRight,      // 右ジャンプ
    JumpLeft,       // 左ジャンプ
    JumpNeutral,    // 垂直ジャンプ
    JumpShortRight, // 右小ジャンプ
    JumpShortLeft,  // 左小ジャンプ
    FallWait,       // 入力なし落下待機
    Count           // 定義数
};

/// <summary>
/// 物理ベースA*探索におけるノード状態
/// </summary>
struct PhysicsState {
    // ワールドX座標
    float x = 0.0f;
    // ワールドY座標
    float y = 0.0f;
    // X軸方向の速度（ワールド単位/秒）
    float vx = 0.0f;
    // Y軸方向の速度（ワールド単位/秒）
    float vy = 0.0f;
    // 地面に着地しているかどうか
    bool isGrounded = false;
    // 左側の壁に接触しているかどうか
    bool isTouchingWallLeft = false;
    // 右側の壁に接触しているかどうか
    bool isTouchingWallRight = false;

    // スタートからの経過フレーム数 g(n)
    int frameCount = 0;
    // ゴールまでの推定残フレーム数 h(n)
    float heuristic = 0.0f;
    // 経路復元用の親ノードインデックス（開始ノードは-1）
    int parentIndex = -1;

    // このマクロアクション中に進んだ1フレーム毎のワールド座標履歴（パス復元用）
    std::vector<Vector3> pathSegment;

    /// <summary>
    /// Weighted A*探索用の総評価コストを算出する
    /// </summary>
    float TotalCost() const { return (static_cast<float>(frameCount) * 0.15f) + (heuristic * 2.8f); }

    bool operator>(const PhysicsState& other) const {
        return TotalCost() > other.TotalCost();
    }
};

/// <summary>
/// マクロアクション（操作の塊）と物理演算による高速A*経路探索クラス
/// </summary>
class PhysicsAStar {
public:
    PhysicsAStar() = default;
    ~PhysicsAStar() = default;

    /// <summary>
    /// マクロアクション単位でスタートからゴールまでの到達可能ルートを探索する
    /// </summary>
    /// <param name="startPos">探索開始位置（ワールド座標）</param>
    /// <param name="goalPos">目標ゴール位置（ワールド座標）</param>
    /// <param name="mapChip">衝突判定に使用するマップチップ（非所有、nullptr時は探索失敗）</param>
    /// <param name="outPathPositions">発見された経路の1フレームごとのワールド座標列の出力先</param>
    /// <param name="params">シミュレーションに用いるプレイヤー物理パラメータ</param>
    /// <param name="maxNodes">探索で展開する最大ノード数上限</param>
    /// <returns>ゴールまでの有効な経路が見つかった場合はtrue</returns>
    bool FindValidPath(
        const Vector3& startPos,
        const Vector3& goalPos,
        MapChip2D* mapChip,
        std::vector<Vector3>& outPathPositions,
        const PlayerParams& params = PlayerParams{},
        int maxNodes = 30000
    );

private:
    /// <summary>
    /// ゴール位置を起点としたグリッド上のBFS距離フィールドを構築する
    /// </summary>
    void BuildDistanceField(MapChip2D* mapChip, const Vector3& goalPos);

    /// <summary>
    /// 距離フィールドと座標差からゴールまでの推定残フレーム数を算出する
    /// </summary>
    float CalculateHeuristic(float cx, float cy, float gx, float gy, const PlayerParams& params, MapChip2D* mapChip) const;

    /// <summary>
    /// 量子化した物理状態を重複探索防止用の64bitハッシュ値へエンコードする
    /// </summary>
    uint64_t EncodeStateHash(float x, float y, float vx, float vy, bool isGrounded, bool isWallL, bool isWallR) const;

    /// <summary>
    /// 現在の接地・壁接触状態から遷移可能なマクロアクション候補一覧を返す
    /// </summary>
    std::vector<MacroActionType> GetAvailableActions(const PhysicsState& state) const;

    /// <summary>
    /// 指定されたマクロアクションを1ステップずつ物理シミュレーションし、生存可否を返す
    /// </summary>
    bool SimulateMacroAction(PhysicsState& state, MacroActionType action, MapChip2D* mapChip, const PlayerParams& params) const;

    /// <summary>
    /// 指定座標におけるプレイヤーAABBとマップ内固体ブロックとの衝突を判定する
    /// </summary>
    bool CheckCollisionAtAABB(float x, float y, const PlayerParams& params, MapChip2D* mapChip) const;

    /// <summary>
    /// プレイヤーAABBがゴール地点またはゴールチップへ到達したか判定する
    /// </summary>
    bool CheckGoalReached(float x, float y, const PlayerParams& params, const Vector3& goalPos, MapChip2D* mapChip) const;

private:
    // 物理シミュレーション用の固定刻み幅（秒、60FPS相当）
    const float FIXED_DELTA_TIME = 1.0f / 60.0f;
    // ヒューリスティック計算用のグリッド距離フィールド [y][x]
    std::vector<std::vector<float>> distanceField_;
    // 距離フィールド生成時のマップ横幅（タイル数）
    int mapW_ = 0;
    // 距離フィールド生成時のマップ縦幅（タイル数）
    int mapH_ = 0;
};


