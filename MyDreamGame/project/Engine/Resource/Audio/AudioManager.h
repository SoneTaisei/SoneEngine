#pragma once
#include "Core/Utility/Structs.h" // SoundDataなどを使うために必要
#include <list>
#include <memory> // std::unique_ptr を使うために必要
#include <string>
#include <map>

/// <summary>
/// IXAudio2SourceVoiceをDestroyVoiceで安全に破棄するためのカスタムデリータ
/// </summary>
struct SourceVoiceDeleter {
    void operator()(IXAudio2SourceVoice *p) const {
        if(p) {
            // Release()ではなくDestroyVoice()で破棄する
            p->DestroyVoice();
        }
    }
};

/// <summary>
/// IXAudio2MasteringVoiceをDestroyVoiceで安全に破棄するためのカスタムデリータ
/// </summary>
struct MasteringVoiceDeleter {
    void operator()(IXAudio2MasteringVoice *p) const {
        if (p)
            p->DestroyVoice();
    }
};

/// <summary>
/// XAudio2およびMedia Foundationを用いてSE・BGM・ループSEの読み込みと再生を管理する静的クラス
/// </summary>
class AudioManager {
public:
    /// <summary>
    /// XAudio2エンジン、マスターボイス、Media Foundationを初期化する
    /// </summary>
    static void Initialize();

    /// <summary>
    /// すべての再生ボイス、音声データ、Media Foundation、XAudio2を終了・解放する
    /// </summary>
    static void Finalize();

    /// <summary>
    /// 音声ファイル（WAV/MP3/AAC等）を読み込みキャッシュする
    /// </summary>
    /// <param name="filename">音声ファイルのパス</param>
    /// <returns>キャッシュキーとして使用するファイルパス文字列への参照</returns>
    static const std::string & LoadSound(const std::string & filename);

    /// <summary>
    /// 単発またはループの音声（主にSE）を再生する
    /// </summary>
    /// <param name="filename">音声ファイルのパス</param>
    /// <param name="volume">音量（0.0f〜1.0f基準）</param>
    /// <param name="loop">無限ループ再生するか</param>
    static void Play(const std::string & filename, float volume = 1.0f, bool loop = false);

    // --- BGM制御 ---
    /// <summary>
    /// 指定したBGMを再生する（既に再生中の場合は音量更新のみ、再生禁止中はリクエストのみ保持する）
    /// </summary>
    /// <param name="filename">音声ファイルのパス</param>
    /// <param name="loop">ループ再生するか</param>
    /// <param name="volume">音量（0.0f〜1.0f基準）</param>
    static void PlayBGM(const std::string & filename, bool loop = true, float volume = 0.5f);

    /// <summary>
    /// 指定したBGMを停止し、再生リクエストからも削除する
    /// </summary>
    static void StopBGM(const std::string & filename);

    /// <summary>
    /// 再生中および予約中のすべてのBGMを停止・削除する
    /// </summary>
    static void StopAllBGM();

    /// <summary>
    /// 指定したBGMを一時停止する
    /// </summary>
    static void PauseBGM(const std::string & filename);

    /// <summary>
    /// 一時停止中のBGMを再開する（再生許可状態が有効な場合のみ）
    /// </summary>
    static void ResumeBGM(const std::string & filename);

    /// <summary>
    /// 指定したBGMの音量を設定する
    /// </summary>
    /// <param name="filename">音声ファイルのパス</param>
    /// <param name="volume">音量（0.0f〜1.0f）</param>
    static void SetBGMVolume(const std::string & filename, float volume);

    /// <summary>
    /// 指定したBGMの現在の音量を取得する（未再生時はリクエスト保持値または0.0f）
    /// </summary>
    static float GetBGMVolume(const std::string & filename);

    /// <summary>
    /// 指定したBGMが現在再生中か確認する
    /// </summary>
    static bool IsBGMPlaying(const std::string & filename);

    /// <summary>
    /// BGMの再生許可フラグを設定する（エディタ停止中のミュート切替用、許可時に予約BGMを一斉開始する）
    /// </summary>
    static void SetBGMPlaybackAllowed(bool allowed);
    static bool IsBGMPlaybackAllowed();

    // --- ループSE制御 ---
    /// <summary>
    /// 明示的に停止するまで無限ループ再生するSE（足音・環境音等）を開始または音量更新する
    /// </summary>
    /// <param name="filename">音声ファイルのパス</param>
    /// <param name="volume">音量（0.0f〜1.0f基準）</param>
    static void PlayLoopSE(const std::string & filename, float volume = 1.0f);

    /// <summary>
    /// 指定したループSEを停止して破棄する
    /// </summary>
    static void StopLoopSE(const std::string & filename);

    /// <summary>
    /// 再生中のすべてのループSEを停止して破棄する
    /// </summary>
    static void StopAllLoopSE();

    /// <summary>
    /// 指定したループSEが現在再生中か確認する
    /// </summary>
    static bool IsLoopSEPlaying(const std::string & filename);

    /// <summary>
    /// 再生中のループSEの音量を設定する
    /// </summary>
    /// <param name="filename">音声ファイルのパス</param>
    /// <param name="volume">音量（0.0f〜1.0f）</param>
    static void SetLoopSEVolume(const std::string & filename, float volume);

    /// <summary>
    /// 毎フレーム呼び出し、再生が終了したSE・単発BGMのボイスを破棄する
    /// </summary>
    static void Update();

private:
    /// <summary>
    /// エディタ停止中などに保留するBGM再生リクエスト情報
    /// </summary>
    struct BGMRequest {
        // ループ再生するか
        bool loop = true;
        // 再生音量（0.0f〜1.0f）
        float volume = 0.5f;
    };

    // BGM用のソースボイスを生成して再生を開始する内部ヘルパー
    static void StartBGMVoice(const std::string & filename, bool loop, float volume);
    // BGM用のソースボイスを停止・破棄する内部ヘルパー
    static void StopBGMVoice(const std::string & filename);

    // XAudio2エンジン本体
    static Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
    // 最終出力先のマスターボイス（xAudio2_より先に解放する必要あり）
    static std::unique_ptr<IXAudio2MasteringVoice, MasteringVoiceDeleter> masterVoice_;

    // 再生中の単発SEボイス管理リスト
    static std::list<std::unique_ptr<IXAudio2SourceVoice, SourceVoiceDeleter>> playingVoices_;

    // 再生中のBGMボイス管理マップ（キー: ファイルパス）
    static std::map<std::string, std::unique_ptr<IXAudio2SourceVoice, SourceVoiceDeleter>> bgmVoices_;

    // 再生中のループSEボイス管理マップ（キー: ファイルパス）
    static std::map<std::string, std::unique_ptr<IXAudio2SourceVoice, SourceVoiceDeleter>> loopSeVoices_;

    // シーン等から要求されたBGM情報（エディタ停止中も保持し、再生許可時に即時開始する）
    static std::map<std::string, BGMRequest> requestedBGMs_;

    // BGM再生を許可するか（エディタ停止中はfalse）
    static bool isBgmPlaybackAllowed_;

    // 読み込み済みPCM音声データのキャッシュマップ（キー: ファイルパス）
    static std::map<std::string, SoundData> soundDatas_;
};