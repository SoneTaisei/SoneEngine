#pragma once
#include <vector>
#include <string>

class MapChip2D;
class ReplayManager;

/// <summary>
/// ステージ上の1つの配置候補マスに割り当てるギミック遺伝子
/// </summary>
struct GimmickGene {
    // ギミック種別（0: 空白, 1: トゲ, 2: 動く床）
    int type = 0;
    // 配置候補のワールドX座標
    float posX = 0.0f;
    // 配置候補のワールドY座標
    float posY = 0.0f;
    // マップチップ配列上のXインデックス
    int chipX = 0;
    // マップチップ配列上のYインデックス
    int chipY = 0;
};

/// <summary>
/// 1ステージ分のギミック配置パターンを表す染色体（個体）
/// </summary>
struct StageChromosome {
    // 候補マスごとのギミック遺伝子配列
    std::vector<GimmickGene> gimmicks;
    // 目標難易度への近さとクリア可能性による適応度スコア
    float fitness = 0.0f;
};

/// <summary>
/// 遺伝的アルゴリズム(GA)を用いて、目標難易度に近づくようギミック配置を自動進化させるクラス
/// </summary>
class LevelEvolutionAI {
public:
    LevelEvolutionAI() = default;
    ~LevelEvolutionAI() = default;

    /// <summary>
    /// 指定された目標難易度に近づくようギミック配置の進化計算を実行する
    /// </summary>
    /// <param name="mapChip">書き換え対象のマップチップ（非所有、nullptr時は即終了）</param>
    /// <param name="replayMgr">ベースリプレイ取得・シミュレーションに使うリプレイマネージャ（非所有、nullptr時は即終了）</param>
    /// <param name="targetDifficulty">目標とする総合難易度スコア</param>
    /// <param name="generations">進化させる世代数</param>
    void RunEvolution(MapChip2D* mapChip, ReplayManager* replayMgr, float targetDifficulty, int generations = 30);

    const std::vector<std::string>& GetEvolutionLogs() const { return evolutionLogs_; }

    /// <summary>
    /// 蓄積された進化ログをすべて消去する
    /// </summary>
    void ClearLogs() { evolutionLogs_.clear(); }

private:
    /// <summary>
    /// マップからギミックを配置可能なグリッド候補地を自動抽出する
    /// </summary>
    void InitializeCandidates(MapChip2D* mapChip);

    /// <summary>
    /// 染色体のギミック配置データをマップチップへ適用する
    /// </summary>
    void ApplyChromosomeToMap(const StageChromosome& chromosome, MapChip2D* mapChip);

    /// <summary>
    /// 現在の個体群をシミュレーションして各個体の適応度を算出する
    /// </summary>
    void EvaluatePopulation(MapChip2D* mapChip, ReplayManager* replayMgr, float targetDifficulty);

    /// <summary>
    /// 選択・交叉・突然変異によって次世代の個体群を生成する
    /// </summary>
    void EvolveNextGeneration();

    /// <summary>
    /// 適応度に基づいて親個体を1つ選択する
    /// </summary>
    StageChromosome SelectParent();

    /// <summary>
    /// 2つの親染色体から新しい子染色体を交叉生成する
    /// </summary>
    StageChromosome Crossover(const StageChromosome& parentA, const StageChromosome& parentB);

    /// <summary>
    /// 染色体内の各遺伝子を一定確率で突然変異させる
    /// </summary>
    void Mutate(StageChromosome& chromosome);

private:
    /// <summary>
    /// ギミック配置候補となるマスの座標情報
    /// </summary>
    struct CandidatePos {
        // ワールド座標とマップチップインデックス
        float x, y;
        // マップチップのX・Yインデックス
        int chipX, chipY;
    };
    // 抽出されたギミック配置候補マスのリスト
    std::vector<CandidatePos> candidates_;
    // 現在の世代を構成する染色体個体群
    std::vector<StageChromosome> population_;
    // UI表示・デバッグ用の進化過程ログ一覧
    std::vector<std::string> evolutionLogs_;

    // 評価後に元のマップ構成を復元するための退避用文字列
    std::string originalMapDataStr_ = "";

    // 1世代あたりの個体数
    const int POPULATION_SIZE = 40;
    // 各遺伝子が突然変異を起こす確率（0.0〜1.0）
    const float MUTATION_RATE = 0.08f;
};
