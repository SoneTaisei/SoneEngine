#pragma once
#include "Game2D/Player/PlayerConfig.h"
#include <vector>
#include <string>
#include <memory>
#include <random>
#include <cstdint>
#include <thread>
#include <atomic>

class KeyboardInput;
class MapChip2D;

/// <summary>
/// リプレイのヘッダー情報（決定論的システム用）
/// </summary>
struct ReplayHeader {
    // 録画・再生・検証開始時の乱数シード
    uint32_t randomSeed = 1337;
    // 固定フレーム時間間隔（秒、既定は60FPS）
    float fixedDeltaTime = 1.0f / 60.0f;
    // リプレイの総フレーム数
    int totalFrames = 0;
};

/// <summary>
/// 決定論的擬似乱数管理クラス
/// </summary>
class DeterministicRandom {
private:
    // メルセンヌ・ツイスタ乱数エンジン
    std::mt19937 engine;
public:
    DeterministicRandom(uint32_t seed = 1337) {
        engine.seed(seed);
    }

    /// <summary>
    /// 指定したシード値で乱数生成器を初期化する
    /// </summary>
    void Initialize(uint32_t seed) {
        engine.seed(seed);
    }

    /// <summary>
    /// 指定範囲 [min, max] の一様整数乱数を取得する
    /// </summary>
    int GetRange(int min, int max) {
        std::uniform_int_distribution<int> dist(min, max);
        return dist(engine);
    }
};

/// <summary>
/// ステージ難易度のスコアリング評価結果
/// </summary>
struct DifficultyScore {
    // 1分あたりのキー操作切り替え回数（Actions Per Minute）
    float averageAPM = 0.0f;
    // 崖際ジャンプ等の操作精度を評価したスコア
    float maxPrecisionScore = 0.0f;
    // プレイヤーの停滞・迷い時間（秒）
    float stagnationDuration = 0.0f;
    // 総合難易度スコア（0〜100以上）
    float finalCalculatedDifficulty = 0.0f;
};


/// <summary>
/// リプレイに記録する動的オブジェクト（動く床・扉・スイッチ等）1個分の状態。
/// 位置・回転・スケール・色・破壊フラグを共通で持ち、固有状態は custom に格納する。
/// </summary>
struct ReplayObjectState {
    // プロバイダごとに一意かつ毎回同じになるオブジェクト識別ID
    uint64_t id = 0;
    // ワールド座標
    Vector3 position = {0.0f, 0.0f, 0.0f};
    // オイラー角回転（ラジアン）
    Vector3 rotation = {0.0f, 0.0f, 0.0f};
    // スケール倍率
    Vector3 scale = {1.0f, 1.0f, 1.0f};
    // 描画カラー（RGBA）
    Vector4 color = {1.0f, 1.0f, 1.0f, 1.0f};
    // 破壊済みかどうか（trueのときは位置等を使わず破壊状態のみ復元する）
    bool destroyed = false;
    // 種類ごとの固有状態（タイマー・開閉率などの浮動小数点配列）
    std::vector<float> custom;
};

/// <summary>
/// 1フレーム分の動的オブジェクト状態（記録対象になったオブジェクトのみ保持する）
/// </summary>
struct ReplayObjectFrame {
    // 当該フレームに存在する動的オブジェクト状態の配列
    std::vector<ReplayObjectState> states;
};

/// <summary>
/// 動的オブジェクトの記録・復元を仲介するインターフェース。
/// マップチップ以外の敵やギミック等をリプレイ対応させる際に実装し ReplayManager へ登録する。
/// </summary>
class IReplayObjectProvider {
public:
    virtual ~IReplayObjectProvider() = default;

    /// <summary>
    /// 記録データ内でIDが衝突しないようにするためのプロバイダ識別名を返す
    /// </summary>
    virtual const char* GetReplayProviderName() const = 0;

    /// <summary>
    /// 現在の動的オブジェクト状態を out へ追記する（id はプロバイダ内のローカルIDを設定する）
    /// </summary>
    virtual void CaptureReplayObjects(std::vector<ReplayObjectState>& out) = 0;

    /// <summary>
    /// 記録された状態へ動的オブジェクトを復元する（id はローカルIDに戻した状態で渡される）
    /// </summary>
    virtual void RestoreReplayObjects(const std::vector<ReplayObjectState>& states) = 0;
};

/// <summary>
/// 1フレーム分のリプレイデータ
/// </summary>
struct FrameData {
    // プレイヤーのワールド座標
    Vector3 position;
    // カメラのワールド座標
    Vector3 cameraPosition;
    // "LRJDCWS" の押下状態を表す7文字＋終端文字の文字列（例: "-R-DC--"）
    char keys[8];
    // プレイヤーの描画カラー（RGBA）
    Vector4 color = {1.0f, 1.0f, 1.0f, 1.0f};
    // プレイヤーのスケール倍率
    Vector3 scale = {1.0f, 1.0f, 1.0f};
    // プレイヤーのオイラー角回転（ラジアン）
    Vector3 rotation = {0.0f, 0.0f, 0.0f};
    // 録画開始からのゲーム内経過時間（秒、動く床の同期用）
    float time = 0.0f;
};

/// <summary>
/// キーフレーム（ブロック）ごとの動的なブレ設定
/// </summary>
struct JitterSetting {
    // 対象キーのインデックス（0〜6）
    int keyIdx;
    // 記録時のブロック開始フレーム番号
    int startFrame;
    // 記録時のブロック終了フレーム番号
    int endFrame;
    // ブレの強さ（±フレーム数）
    int maxJitter;
};

/// <summary>
/// タイムライン上に適用されたマクロの記録
/// </summary>
struct AppliedMacro {
    // 適用されたマクロ名
    std::string name;
    // 適用開始フレーム番号
    int startFrame;
    // 適用継続フレーム数
    int duration;
};

/// <summary>
/// 1プレイ全体のリプレイデータ
/// </summary>
struct ReplayData {
    // 保存時のファイル名
    std::string filename;
    // 録画日時の文字列表記
    std::string dateStr;
    // このリプレイを録画した時のマップファイル名
    std::string stageFilename;
    // このリプレイを録画した時の生マップデータ文字列
    std::string mapDataStr;
    // 録画開始時のプレイヤー初期ワールド座標
    Vector3 playerInitPos;
    // 録画開始時のカメラ初期ワールド座標
    Vector3 cameraInitPos;
    // 総フレーム数
    int totalFrames = 0;
    // 1フレームごとの記録データ配列 (STR)
    std::vector<FrameData> frames;
    // MMLに圧縮された5つのキー状態トラック（T0:左右, T1:ジャンプ, T2:ダッシュ, T3:壁張り付き, T4:上下）
    std::string mmlTracks[5];
    // 動的ブレ設定のリスト
    std::vector<JitterSetting> jitters;
    // タイムライン上へ適用したマクロの履歴
    std::vector<AppliedMacro> appliedMacros;
    // frames と同じ長さの動的オブジェクト状態配列（空なら未記録の旧リプレイ）
    std::vector<ReplayObjectFrame> objectFrames;

    // このリプレイデータの一意なID（未割り当て時は-1）
    int id = -1;
    // 派生元リプレイデータのID（ルートの場合は-1）
    int parentId = -1;
};

/// <summary>
/// マクロを構成する1つのブロック（一定フレーム続く入力状態）
/// </summary>
struct MacroBlock {
    // 入力状態を維持するフレーム数
    int duration = 10;
    // その間押されているキー "LRJDCWS" を表す文字列
    char keys[8] = "-------";
};

/// <summary>
/// 登録された入力マクロ
/// </summary>
struct ReplayMacro {
    // マクロの識別名
    std::string name;
    // 時系列順に並んだ入力ブロックの配列
    std::vector<MacroBlock> blocks;
};

/// <summary>
/// リプレイの録画・再生・編集・ファイル保存・自動テストを管理するシングルトンクラス
/// </summary>
class ReplayManager {
public:
    static ReplayManager* GetInstance();

    // --- 録画制御 ---

    /// <summary>
    /// リプレイの録画を開始し、初期座標・マップ状態・シード値を記録する
    /// </summary>
    /// <param name="initPos">録画開始時のプレイヤー初期ワールド座標</param>
    /// <param name="cameraInitPos">録画開始時のカメラ初期ワールド座標</param>
    /// <param name="mapDataStr">録画時点の生マップデータ文字列</param>
    void StartRecord(const Vector3& initPos, const Vector3& cameraInitPos, const std::string& mapDataStr = "");

    /// <summary>
    /// 現在の1フレーム分の入力・座標・動的オブジェクト状態を録画バッファへ記録する
    /// </summary>
    void RecordFrame(const Vector3& pos, const Vector3& cameraPos, const Vector4& color = {1.0f, 1.0f, 1.0f, 1.0f}, const Vector3& scale = {1.0f, 1.0f, 1.0f}, const Vector3& rotation = {0.0f, 0.0f, 0.0f});

    /// <summary>
    /// 録画を終了し、記録データを履歴およびファイルへ確定保存する
    /// </summary>
    void StopRecord();

    /// <summary>
    /// 録画バッファ末尾から1フレーム分のデータを取り出す（巻き戻し用）
    /// </summary>
    /// <param name="outFrame">取り出したフレームデータの出力先</param>
    /// <returns>取り出しに成功した場合はtrue（バッファ空時はfalse）</returns>
    bool PopRecordedFrame(FrameData& outFrame);

    /// <summary>
    /// バグ検知時に現在のリプレイデータをレポート付きで自動保存する
    /// </summary>
    void TriggerBugReport(const std::string& reason);

    // --- 再生制御 ---

    /// <summary>
    /// 指定された履歴またはファイルからリプレイの再生を開始する
    /// </summary>
    /// <param name="historyIndex">再生対象の履歴インデックス（0以上）、ファイル指定時は-1</param>
    /// <param name="filepath">再生対象の .mml ファイルパス（履歴指定時は空文字）</param>
    void StartPlayback(int historyIndex = -1, const std::string& filepath = "");

    /// <summary>
    /// リプレイの再生を停止し、再生フラグをリセットする
    /// </summary>
    void StopPlayback();

    /// <summary>
    /// 再生中のリプレイを一時停止する
    /// </summary>
    void PausePlayback();

    /// <summary>
    /// 一時停止中のリプレイ再生を再開する
    /// </summary>
    void ResumePlayback();

    /// <summary>
    /// 再生途中からプレイヤー操作へ割り込み（乗っ取り）し、続きから録画へ切り替える
    /// </summary>
    void TakeoverPlayback();

    /// <summary>
    /// 再生は開始せず、残像表示などの参照用にリプレイを選択状態にする
    /// </summary>
    void SelectReplay(int historyIndex = -1, const std::string& filepath = "");

    /// <summary>
    /// リプレイ再生の現在フレームを進め、プレイヤーとカメラの座標を更新する
    /// </summary>
    /// <param name="playerPos">更新するプレイヤーのワールド座標</param>
    /// <param name="cameraPos">更新するカメラのワールド座標</param>
    void UpdatePlayback(Vector3& playerPos, Vector3& cameraPos);

    // --- タイムライン編集用ユーティリティ ---

    /// <summary>
    /// 指定フレームの指定キー入力を切り替えてMMLおよび座標を再構築する
    /// </summary>
    void ApplyTimelineEdit(int frameIdx, int keyIdx, bool active);

    /// <summary>
    /// 指定トラックの指定フレーム範囲にキー入力状態を一括設定する
    /// </summary>
    void SetTrackKeyRange(int trackIdx, int startFrame, int endFrame, bool active);

    /// <summary>
    /// 指定トラック上の入力ブロック範囲を新しいフレーム範囲へ移動・伸縮する
    /// </summary>
    void ModifyBlockRange(int trackIdx, int oldStart, int oldEnd, int newStart, int newEnd);

    /// <summary>
    /// 指定トラックの指定フレーム範囲の入力ブロックを削除する
    /// </summary>
    void DeleteBlockRange(int trackIdx, int startFrame, int endFrame);

    /// <summary>
    /// 指定開始フレームへ登録済み入力マクロを流し込む
    /// </summary>
    void ApplyMacro(int startFrame, const ReplayMacro& macro);

    /// <summary>
    /// フレーム配列(STR)からMML圧縮トラックを再構築する
    /// </summary>
    void RebuildMmlFromFrames(ReplayData& data);
    void RebuildMmlFromCurrentFrames() { RebuildMmlFromFrames(currentReplay_); }

    /// <summary>
    /// MMLトラックからフレーム配列(STR)を展開・再構築する
    /// </summary>
    void RebuildFramesFromMml(ReplayData& data);

    // --- 動的オブジェクトのリプレイ対応 ---

    /// <summary>
    /// 動的オブジェクトの状態収集・復元を行うプロバイダを登録する
    /// </summary>
    /// <param name="provider">登録するプロバイダ（非所有、nullptr不可）</param>
    void RegisterObjectProvider(IReplayObjectProvider* provider);

    /// <summary>
    /// 登録済みの動的オブジェクトプロバイダを解除する
    /// </summary>
    /// <param name="provider">解除するプロバイダ（非所有）</param>
    void UnregisterObjectProvider(IReplayObjectProvider* provider);

    /// <summary>
    /// 指定フレームに記録された動的オブジェクト状態をすべてのプロバイダへ復元する
    /// </summary>
    void RestoreObjectsAtFrame(int frame);

    /// <summary>
    /// 巻き戻し中に、録画バッファ末尾の現在位置に対応する動的オブジェクト状態を復元する
    /// </summary>
    void RestoreRecordedObjectsAtCurrent();
    bool HasObjectRecords() const { return !currentReplay_.objectFrames.empty(); }

    // --- ゲーム内時刻（共有クロック） ---

    /// <summary>
    /// ゲーム内共有クロックを更新する（再生中は記録されたフレーム時刻に同期する）
    /// </summary>
    /// <param name="deltaTime">フレーム経過時間（秒）</param>
    void UpdatePlayClock(float deltaTime);
    float GetPlayTime() const { return playTime_; }
    float GetPlayDeltaTime() const { return playDeltaTime_; }
    void ResetPlayClock() { playTime_ = 0.0f; playDeltaTime_ = 0.0f; }

    /// <summary>
    /// 指定フレームに記録されているゲーム内経過時刻（秒）を取得する
    /// </summary>
    float GetFrameTime(int frame) const;

    /// <summary>
    /// タイムライン編集後にフレーム数・時刻列・動的オブジェクト記録の長さ整合性を揃える
    /// </summary>
    static void NormalizeFrameRecords(ReplayData& data);

    // --- ファイルI/O ---

    /// <summary>
    /// リプレイデータを .mml ファイルへ保存する
    /// </summary>
    bool SaveToFile(const ReplayData& data, const std::string& filename);

    /// <summary>
    /// 指定パスの .mml ファイルからリプレイデータを読み込む
    /// </summary>
    bool LoadFromFile(const std::string& filepath, ReplayData& outData);

    // --- 保存済みファイルリスト管理 ---

    /// <summary>
    /// 保存済みリプレイファイルの一覧を再読み込みする
    /// </summary>
    void LoadSavedList();

    /// <summary>
    /// 指定された保存済みリプレイファイルを削除し、一覧を更新する
    /// </summary>
    void DeleteSavedFile(const std::string& filepath);

    // --- マクロ管理 ---

    /// <summary>
    /// 登録済み入力マクロ一覧をファイルから読み込む
    /// </summary>
    void LoadMacros();

    /// <summary>
    /// 登録済み入力マクロ一覧をファイルへ保存する
    /// </summary>
    void SaveMacros();
    const std::vector<ReplayMacro>& GetMacros() const { return macros_; }

    /// <summary>
    /// 新しい入力マクロを登録しファイルへ保存する
    /// </summary>
    void AddMacro(const ReplayMacro& macro);

    /// <summary>
    /// 指定インデックスの入力マクロを削除しファイルへ保存する
    /// </summary>
    void RemoveMacro(int index);

    // --- マクロ録画用 ---
    void ReserveMacroRecording(const std::string& name) { isRecordingMacro_ = true; macroRecordingName_ = name; }
    void CancelMacroRecording() { isRecordingMacro_ = false; macroRecordingName_ = ""; temporaryRecordedFrames_.clear(); }
    bool IsRecordingMacro() const { return isRecordingMacro_; }

    // --- 自動テスト・難易度解析・物理A* ---

    /// <summary>
    /// 現在のリプレイに入力揺らぎを加えて複数回高速シミュレーションするモンキーテストを実行する
    /// </summary>
    /// <param name="mapChip">判定対象のマップチップ（非所有）</param>
    /// <param name="iterations">テスト試行回数</param>
    /// <param name="jitterChance">各フレームで入力揺らぎを発生させる確率（%）</param>
    void ExecuteFastMonkeyTest(MapChip2D* mapChip, int iterations = 10, int jitterChance = 5);

    /// <summary>
    /// リプレイデータとマップ構成からステージの難易度スコアを解析する
    /// </summary>
    DifficultyScore AnalyzeReplayDifficulty(const std::vector<FrameData>& replayData, MapChip2D* mapChip);

    /// <summary>
    /// 入力フレーム列をマップ上で物理シミュレーションし、移動軌跡フレーム列を生成する
    /// </summary>
    std::vector<FrameData> SimulateMacro(const std::vector<FrameData>& perfectMacro, MapChip2D* mapChip);
    class LevelEvolutionAI* GetLevelEvolutionAI() { return levelEvolutionAI_.get(); }

    /// <summary>
    /// 別スレッドで物理ベースA*のゴール到達経路探索を非同期実行する
    /// </summary>
    /// <param name="startPos">探索開始ワールド座標</param>
    /// <param name="goalPos">目標ゴールワールド座標</param>
    /// <param name="mapChip">衝突判定に使うマップチップ（非所有）</param>
    /// <param name="params">プレイヤー物理パラメータ</param>
    /// <param name="maxNodes">探索展開ノード数上限</param>
    void ExecuteAStarAsync(const Vector3& startPos, const Vector3& goalPos, MapChip2D* mapChip, const PlayerParams& params = PlayerParams{}, int maxNodes = 30000);
    bool IsAISearching() const { return isAISearching_.load(); }

    void SetAIPathPositions(const std::vector<Vector3>& path) { aiPathPositions_ = path; }
    const std::vector<Vector3>& GetAIPathPositions() const { return aiPathPositions_; }
    void ClearAIPathPositions() { aiPathPositions_.clear(); }

    bool IsShowAIGhost() const { return showAIGhost_; }
    void SetShowAIGhost(bool show) { showAIGhost_ = show; }

    const std::string& GetAIPathStatusMsg() const { return aiPathStatusMsg_; }
    void SetAIPathStatusMsg(const std::string& msg) { aiPathStatusMsg_ = msg; }

    uint32_t GetRandomSeed() const { return replayHeader_.randomSeed; }
    void SetRandomSeed(uint32_t seed) { replayHeader_.randomSeed = seed; deterministicRandom_.Initialize(seed); }
    DeterministicRandom& GetDeterministicRandom() { return deterministicRandom_; }
    const ReplayHeader& GetReplayHeader() const { return replayHeader_; }

    const std::vector<std::string>& GetMonkeyTestLogs() const { return monkeyTestLogs_; }
    void ClearMonkeyTestLogs() { monkeyTestLogs_.clear(); }
    const DifficultyScore& GetLastAnalyzedScore() const { return lastAnalyzedScore_; }

    // --- ゲッター・セッター ---
    bool IsRecording() const { return isRecording_; }
    bool IsPlaying() const { return isPlaying_; }
    bool IsPaused() const { return isPaused_; }
    int GetCurrentFrame() const { return currentFrame_; }
    int GetRecordedFrameCount() const { return static_cast<int>(temporaryRecordedFrames_.size()); }
    /// <summary>
    /// 再生中の現在フレーム位置を指定位置へシークし、動的オブジェクト状態を同期する
    /// </summary>
    void SetCurrentFrame(int frame);
    bool IsForceSnapNextFrame() const { return forceSnapNextFrame_; }

    bool IsLoopPlay() const { return isLoopPlay_; }
    void SetLoopPlay(bool enable) { isLoopPlay_ = enable; }

    bool IsSnapEnabled() const { return isSnapEnabled_; }
    void SetSnapEnabled(bool enable) { isSnapEnabled_ = enable; }

    bool IsInterpolationEnabled() const { return isInterpolationEnabled_; }
    void SetInterpolationEnabled(bool enable) { isInterpolationEnabled_ = enable; }

    const ReplayData& GetCurrentReplay() const { return currentReplay_; }
    void SetCurrentReplay(const ReplayData& replay) { currentReplay_ = replay; }
    const std::vector<ReplayData>& GetHistory() const { return history_; }
    const std::vector<std::string>& GetSavedList() const { return savedList_; }

    void SetCurrentStageFilename(const std::string& filename) { currentStageFilename_ = filename; }
    const std::string& GetCurrentMapDataStr() const { return currentMapDataStr_; }
    const std::vector<FrameData>& GetTemporaryRecordedFrames() const { return temporaryRecordedFrames_; }

private:
    ReplayManager();
    ~ReplayManager();
    ReplayManager(const ReplayManager&) = delete;
    ReplayManager& operator=(const ReplayManager&) = delete;

    /// <summary>
    /// MML・ブレ設定・タイムライン情報から再生実行用のキー配列を生成する
    /// </summary>
    void GenerateRuntimeKeys();

    /// <summary>
    /// 登録済みプロバイダから現在の動的オブジェクト状態を1フレーム分収集する
    /// </summary>
    void CaptureObjectsForRecording();

    /// <summary>
    /// 1フレーム分の動的オブジェクト状態をID上位ビットに応じて各プロバイダへ振り分け復元する
    /// </summary>
    void RestoreObjectStates(const ReplayObjectFrame& objectFrame);

    /// <summary>
    /// 指定ワールド座標における簡易衝突判定を行う
    /// </summary>
    bool CheckCollisionAt(float x, float y, MapChip2D* mapChip) const;

private:
    // 決定論的リプレイのヘッダー情報
    ReplayHeader replayHeader_;
    // 決定論的乱数発生器
    DeterministicRandom deterministicRandom_{ 1337 };
    // モンキーテストの実行結果ログ一覧
    std::vector<std::string> monkeyTestLogs_;
    // 直近で解析したステージ難易度スコア
    DifficultyScore lastAnalyzedScore_;
    // 物理A*で算出されたAI探索経路（ワールド座標列）
    std::vector<Vector3> aiPathPositions_;
    // ビューポート上にAI探索ゴーストを描画するかどうか
    bool showAIGhost_ = true;
    // AI経路探索の進行・結果ステータスメッセージ
    std::string aiPathStatusMsg_ = "";
    // 非同期A*探索用のワーカースレッド
    std::thread aiSearchThread_;
    // 非同期A*探索が実行中かどうかを示すアトミックフラグ
    std::atomic<bool> isAISearching_{ false };

    // 現在リプレイを録画中かどうか
    bool isRecording_ = false;
    // 現在リプレイを再生中かどうか
    bool isPlaying_ = false;
    // リプレイ再生を一時停止中かどうか
    bool isPaused_ = false;
    // 末尾到達時に先頭へ戻ってループ再生するかどうか
    bool isLoopPlay_ = true;
    // 再生フレームへ座標を直接スナップ同期するかどうか
    bool isSnapEnabled_ = false;
    // フレーム間の座標補間を行うかどうか
    bool isInterpolationEnabled_ = false;
    // シーク直後の次フレームで強制的に座標スナップするためのフラグ
    bool forceSnapNextFrame_ = false;
    // 再生中に座標ズレ（Desync）をすでにログ出力済みかどうか
    bool hasLoggedDesync_ = false;
    // 再生中の割り込み（乗っ取り）から継続録画を行っているかどうか
    bool isTakeoverRecording_ = false;
    // マクロ登録用の録画モード中かどうか
    bool isRecordingMacro_ = false;
    // 録画完了時に登録するマクロ名
    std::string macroRecordingName_ = "";
    // 乗っ取りが発生したフレーム番号
    int takeoverFrame_ = 0;
    // 乗っ取り元のReplayData識別ID（未設定時は-1）
    int takeoverSourceId_ = -1;
    // 次に生成するReplayDataへ割り当てる連番ID
    int nextReplayId_ = 1;
    // 再生・シーク中の現在フレームインデックス
    int currentFrame_ = 0;

    // 録画開始時のプレイヤー初期ワールド座標
    Vector3 playerInitPos_ = { 0.0f, 0.0f, 0.0f };
    // 録画開始時のカメラ初期ワールド座標
    Vector3 cameraInitPos_ = { 0.0f, 0.0f, 0.0f };
    // 録画時に参照するマップファイル名
    std::string currentStageFilename_ = "";
    // 録画時に参照する生マップデータ文字列
    std::string currentMapDataStr_ = "";
    // 録画中フレームデータの一時蓄積バッファ
    std::vector<FrameData> temporaryRecordedFrames_;

    // 現在アクティブなリプレイデータ（再生・タイムライン編集対象）
    ReplayData currentReplay_;
    // 直近のプレイ履歴（0: 最新、最大3件程度を保持）
    std::vector<ReplayData> history_;
    // 保存済みリプレイファイル名一覧
    std::vector<std::string> savedList_;
    // 登録されている入力マクロのリスト
    std::vector<ReplayMacro> macros_;

    // 動的オブジェクトの状態収集・復元を行う登録プロバイダ一覧（非所有）
    std::vector<IReplayObjectProvider*> objectProviders_;
    // 録画中の動的オブジェクト状態バッファ（temporaryRecordedFrames_ と同じ長さ）
    std::vector<ReplayObjectFrame> temporaryRecordedObjects_;
    // 収集時の毎フレーム動的確保を避けるための再利用スクラッチバッファ
    std::vector<ReplayObjectState> objectCaptureScratch_;
    // 再生・録画間で同期されるゲーム内共有時刻（秒）
    float playTime_ = 0.0f;
    // 直近1フレームで進行したゲーム内時間（秒）
    float playDeltaTime_ = 0.0f;

    // ステージ難易度の自動進化を行うAIインスタンス
    std::unique_ptr<class LevelEvolutionAI> levelEvolutionAI_;
    // 再生実行時に使用するフレームごとの7文字入力キー配列
    std::vector<std::string> runtimeKeys_;
};
