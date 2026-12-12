#pragma once
#include "Core/Utility/Structs.h"
#include <vector>
#include <string>

class MapChip2D;
struct FrameData;
struct DifficultyScore;

/// <summary>
/// リプレイデータを用いた高速モンキーテストおよびステージ難易度解析を行うクラス
/// </summary>
class ReplayTester {
public:
    ReplayTester() = default;
    ~ReplayTester() = default;

    /// <summary>元リプレイにランダムな入力ブレ(Jitter)を混ぜて複数回シミュレーションし、スタックや落下等の異常を検出する</summary>
    void ExecuteFastMonkeyTest(MapChip2D* mapChip, const Vector3& playerInitPos, const std::vector<FrameData>& originalFrames, uint32_t randomSeed, int iterations, int jitterChance, std::vector<std::string>& outLogs);
    /// <summary>リプレイの操作頻度(APM)・精密さ・停滞時間からステージの総合難易度スコアを算出する</summary>
    DifficultyScore AnalyzeReplayDifficulty(const std::vector<FrameData>& replayData, MapChip2D* mapChip);

private:
    /// <summary>簡易AABBによるマップチップとの衝突判定</summary>
    bool CheckCollisionAt(float x, float y, MapChip2D* mapChip) const;
    /// <summary>プレイヤー足元から直近の床までの距離を計測する</summary>
    float CalculateDistanceToGround(const Vector3& playerPos, MapChip2D* mapChip) const;
};
