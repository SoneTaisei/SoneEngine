#pragma once
#include <string>
#include <vector>

struct ReplayData;
struct ReplayMacro;

/// <summary>
/// タイムライン上の1トラックに対応するキー配列位置と表示文字の組
/// </summary>
struct ReplayTrackKeyInfo {
    // FrameData::keys 配列内のインデックス
    int keyPos;
    // 入力ON時に記録する識別文字
    char keyChar;
};

/// <summary>
/// タイムライン上のキー入力編集および、フレーム配列(STR)とMMLトラックの相互変換を行うユーティリティクラス
/// </summary>
class ReplayTimelineEditor {
public:
    /// <summary>トラック番号 (0〜6) に対応するキー配列位置と文字を取得する</summary>
    static ReplayTrackKeyInfo GetTrackKeyInfo(int trackIdx);
    /// <summary>指定フレーム・指定トラックのキー入力状態を1フレーム分書き換える</summary>
    static void ApplyTimelineEdit(ReplayData& data, int frameIdx, int keyIdx, bool active);
    /// <summary>指定範囲 [startFrame, endFrame) のキー入力を一括でON/OFFする</summary>
    static void SetTrackKeyRange(ReplayData& data, int trackIdx, int startFrame, int endFrame, bool active);
    /// <summary>タイムライン上のブロックを旧範囲から新範囲へ移動・リサイズする</summary>
    static void ModifyBlockRange(ReplayData& data, int trackIdx, int oldStart, int oldEnd, int newStart, int newEnd);
    /// <summary>指定範囲のキー入力ブロックを削除（'-'でクリア）する</summary>
    static void DeleteBlockRange(ReplayData& data, int trackIdx, int startFrame, int endFrame);
    /// <summary>登録済みマクロを指定フレームから流し込む</summary>
    static void ApplyMacro(ReplayData& data, int startFrame, const ReplayMacro& macro);
    /// <summary>フレーム配列(frames)から圧縮形式のMMLトラック(mmlTracks)を再生成する</summary>
    static void RebuildMmlFromFrames(ReplayData& data);
    /// <summary>MMLトラック(mmlTracks)を展開してフレーム配列(frames)を再構築する</summary>
    static void RebuildFramesFromMml(ReplayData& data);

private:
    /// <summary>1トラック分の文字配列をランレングス形式のMML文字列へ圧縮する（例: "L15 N10 R5"）</summary>
    static std::string EncodeTrackToMml(const std::vector<char>& rawTrack);
    /// <summary>MML文字列を展開して1フレームごとの文字配列へ戻す</summary>
    static std::vector<char> DecodeMmlToTrack(const std::string& mmlStr, int expectedFrames);
};
