#pragma once
#include <vector>
#include <string>

class MapChip2D;
class ReplayManager;

/// <summary>
/// ステージ上の1つの配置候補マスに割り当てるギミック遺伝子
/// </summary>
struct GimmickGene {
    int type = 0; // 0: 空白, 1: トゲ, 2: 動く床(リフト)
    float posX = 0.0f;
    float posY = 0.0f;
    int chipX = 0;
    int chipY = 0;
};

/// <summary>
/// 1ステージ分のギミック配置パターンを表す染色体（個体）
/// </summary>
struct StageChromosome {
    std::vector<GimmickGene> gimmicks;
    float fitness = 0.0f; // 目標難易度への近さとクリア可能性による適応度スコア
};

/// <summary>
/// 遺伝的アルゴリズム(GA)を用いて、目標難易度に近づくようギミック配置を自動進化させるクラス
/// </summary>
class LevelEvolutionAI {
public:
    LevelEvolutionAI() = default;
    ~LevelEvolutionAI() = default;

    // 進化プロセスを実行するメインメソッド
    void RunEvolution(MapChip2D* mapChip, ReplayManager* replayMgr, float targetDifficulty, int generations = 30);

    const std::vector<std::string>& GetEvolutionLogs() const { return evolutionLogs_; }
    void ClearLogs() { evolutionLogs_.clear(); }

private:
    // マップからギミック配置可能なグリッドを自動選定
    void InitializeCandidates(MapChip2D* mapChip);
    
    // 染色体（配置データ）をマップチップに適用
    void ApplyChromosomeToMap(const StageChromosome& chromosome, MapChip2D* mapChip);
    
    // 適応度評価
    void EvaluatePopulation(MapChip2D* mapChip, ReplayManager* replayMgr, float targetDifficulty);
    
    // 次世代生成（選択・交叉・突然変異）
    void EvolveNextGeneration();
    
    StageChromosome SelectParent();
    StageChromosome Crossover(const StageChromosome& parentA, const StageChromosome& parentB);
    void Mutate(StageChromosome& chromosome);

private:
    struct CandidatePos {
        float x, y;
        int chipX, chipY;
    };
    std::vector<CandidatePos> candidates_;
    std::vector<StageChromosome> population_;
    std::vector<std::string> evolutionLogs_;
    
    std::string originalMapDataStr_ = ""; // ベースマップ復元用

    const int POPULATION_SIZE = 40;
    const float MUTATION_RATE = 0.08f; // 8%の確率で突然変異
};
